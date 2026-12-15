#include "navigationsystem_p.h"

#include "crowdagent_p.h"
#include "navigationagentsize_p.h"
#include "navigationmesh_p.h"
#include "navigationnode_p.h"
#include "navigationqueryfilter_p.h"

#include <QtQuick3D/private/qquick3dnode_p.h>
#include <QtQuick3D/private/qquick3dviewport_p.h>

#include <QtConcurrent/QtConcurrent>
#include <QtCore/QRandomGenerator>
#include <QtCore/QTimer>
#include <QtCore/QtMath>

#include <Recast.h>
#include <DetourCrowd.h>
#include <DetourCommon.h>
#include <DetourNavMesh.h>
#include <DetourNavMeshBuilder.h>
#include <DetourNavMeshQuery.h>

#include <cstring>
#include <limits>

QT_BEGIN_NAMESPACE

Q_LOGGING_CATEGORY(lcQuick3dRecastNavigation, "qt.quick3d.recastnavigation")

struct NavigationSystemManager
{
    QList<NavigationSystem *> systems;
    QList<NavigationNode *> orphans;
};

static NavigationSystemManager systemManager;

NavigationSystem::NavigationSystem(QObject *parent)
    : QObject(parent)
{
    connect(&m_buildWatcher, &QFutureWatcher<QList<QFuture<NavMeshBuild>>>::finished,
            this, &NavigationSystem::finishRebuild);
    connect(&m_tileWatcher, &QFutureWatcher<TileUpdate>::finished,
            this, &NavigationSystem::finishTileUpdate);

    systemManager.systems.append(this);
    matchOrphanNodes();
}

NavigationSystem::~NavigationSystem()
{
    freeCrowd();
    m_shuttingDown = true;
    disconnect(&m_buildWatcher, nullptr, this, nullptr);
    m_buildSynchronizer.waitForFinished();
    const auto results = takeBuildResults();
    for (const auto &result : results)
        dtFreeNavMesh(result.mesh);
    m_buildWatcher.setFuture({});
    disconnect(&m_tileWatcher, nullptr, this, nullptr);
    m_tileWatcher.waitForFinished();
    if (m_tileUpdateRunning && m_tileWatcher.future().resultCount() > 0) {
        const auto update = m_tileWatcher.result();
        for (const auto &tile : update.tiles)
            dtFree(tile.data);
    }
    freeAgentMeshes(m_agentMeshes);
    freeAgentMeshes(m_buildJobs);
    systemManager.systems.removeAll(this);
}

void NavigationSystem::classBegin() {}

void NavigationSystem::componentComplete()
{
    matchOrphanNodes();
}

QQuick3DNode *NavigationSystem::scene() const
{
    return m_scene;
}

void NavigationSystem::setScene(QQuick3DNode *scene)
{
    if (m_scene == scene)
        return;

    const QList<NavigationNode *> previousNodes = m_nodes;
    for (auto *node : previousNodes)
        deregisterNode(node);

    m_scene = scene;

    bool sceneOk = true;
    if (scene) {
        for (auto *system : std::as_const(systemManager.systems)) {
            if (system != this && system->scene() == scene) {
                qCWarning(lcQuick3dRecastNavigation) << "Scene is already associated with a NavigationSystem";
                sceneOk = false;
            }
        }
    }

    if (sceneOk) {
        findNavigationNodes();
        matchOrphanNodes();
    }

    for (auto *node : std::as_const(m_nodes)) {
        if (qobject_cast<NavigationMesh *>(node)) {
            updateNavMesh();
            break;
        }
    }
    emit sceneChanged();
}

QQuick3DNode *NavigationSystem::viewport() const
{
    return m_viewport;
}

void NavigationSystem::setViewport(QQuick3DNode *viewport)
{
    if (m_viewport == viewport)
        return;

    m_viewport = viewport;

    // without a scene the viewport is the root
    if (!m_scene) {
        const QList<NavigationNode *> previousNodes = m_nodes;
        for (auto *node : previousNodes)
            deregisterNode(node);

        findNavigationNodes();
        matchOrphanNodes();
    }

    emit viewportChanged();
}

void NavigationSystem::advanceCrowd(float dt)
{
    step(dt);
}

float NavigationSystem::cellSize() const
{
    return m_cellSize;
}

void NavigationSystem::setCellSize(float cellSize)
{
    if (qFuzzyCompare(m_cellSize, cellSize))
        return;

    m_cellSize = cellSize;
    emit cellSizeChanged();
}

float NavigationSystem::cellHeight() const
{
    return m_cellHeight;
}

void NavigationSystem::setCellHeight(float cellHeight)
{
    if (qFuzzyCompare(m_cellHeight, cellHeight))
        return;

    m_cellHeight = cellHeight;
    emit cellHeightChanged();
}

int NavigationSystem::tileSize() const
{
    return m_tileSize;
}

void NavigationSystem::setTileSize(int tileSize)
{
    if (m_tileSize == tileSize)
        return;

    if (tileSize < 1) {
        qWarning() << "Warning: 'tileSize' must be greater than zero, ignored";
        return;
    }

    m_tileSize = tileSize;
    emit tileSizeChanged();
}

float NavigationSystem::agentHeight() const
{
    return m_agentHeight;
}

void NavigationSystem::setAgentHeight(float agentHeight)
{
    if (qFuzzyCompare(m_agentHeight, agentHeight))
        return;

    m_agentHeight = agentHeight;
    emit agentHeightChanged();
}

float NavigationSystem::agentDiameter() const
{
    return m_agentDiameter;
}

void NavigationSystem::setAgentDiameter(float agentDiameter)
{
    if (qFuzzyCompare(m_agentDiameter, agentDiameter))
        return;

    m_agentDiameter = agentDiameter;
    emit agentDiameterChanged();
}

float NavigationSystem::agentMaxClimb() const
{
    return m_agentMaxClimb;
}

void NavigationSystem::setAgentMaxClimb(float agentMaxClimb)
{
    if (qFuzzyCompare(m_agentMaxClimb, agentMaxClimb))
        return;

    m_agentMaxClimb = agentMaxClimb;
    emit agentMaxClimbChanged();
}

float NavigationSystem::agentMaxSlope() const
{
    return m_agentMaxSlope;
}

void NavigationSystem::setAgentMaxSlope(float agentMaxSlope)
{
    if (qFuzzyCompare(m_agentMaxSlope, agentMaxSlope))
        return;

    m_agentMaxSlope = agentMaxSlope;
    emit agentMaxSlopeChanged();
}

int NavigationSystem::maxAgents() const
{
    return m_maxAgents;
}

void NavigationSystem::setMaxAgents(int maxAgents)
{
    if (m_maxAgents == maxAgents)
        return;

    if (maxAgents < 1) {
        qWarning() << "Warning: 'maxAgents' must be greater than zero, ignored";
        return;
    }

    for (const auto &slot : std::as_const(m_agentMeshes)) {
        if (slot.crowd) {
            qWarning() << "Warning: Changing 'maxAgents' after the crowd is initialized will have no effect";
            return;
        }
    }

    m_maxAgents = maxAgents;
    emit maxAgentsChanged();
}

QQmlListProperty<NavigationAgentSize> NavigationSystem::agentSizes()
{
    return QQmlListProperty<NavigationAgentSize>(this, nullptr, qmlAppendAgentSize, qmlAgentSizeCount,
                                                 qmlAgentSizeAt, qmlClearAgentSizes);
}

NavigationSystem::Status NavigationSystem::status() const
{
    return m_status;
}

NavigationSystem *NavigationSystem::getSystem(QQuick3DNode *node)
{
    if (!node)
        return nullptr;

    for (auto *system : std::as_const(systemManager.systems)) {
        auto *root = system->nodeRoot();
        if (!root)
            continue;

        QQuick3DNode *current = node;
        if (current == root)
            return system;

        while (current->parentNode()) {
            current = current->parentNode();
            if (current == root)
                return system;
        }
    }

    return nullptr;
}

void NavigationSystem::registerNode(NavigationNode *node)
{
    if (!node)
        return;

    const bool rebuild = node->needsNavMeshRebuild();
    auto *system = getSystem(node);
    if (!system) {
        for (auto *existing : std::as_const(systemManager.systems)) {
            const bool removed = existing->m_nodes.removeAll(node) > 0;
            if (!removed)
                continue;
            disconnect(node, &NavigationNode::needsRebuild, existing, &NavigationSystem::nodeChanged);
            node->cleanup();
            if (existing->m_obstacleNodes.remove(node))
                existing->updateObstacles();
            else if (rebuild)
                existing->updateNavMesh();
        }
        if (!systemManager.orphans.contains(node))
            systemManager.orphans.append(node);
        return;
    }

    systemManager.orphans.removeAll(node);
    for (auto *existing : std::as_const(systemManager.systems)) {
        if (existing == system)
            continue;
        const bool removed = existing->m_nodes.removeAll(node) > 0;
        if (!removed)
            continue;
        disconnect(node, &NavigationNode::needsRebuild, existing, &NavigationSystem::nodeChanged);
        node->cleanup();
        if (existing->m_obstacleNodes.remove(node))
            existing->updateObstacles();
        else if (rebuild)
            existing->updateNavMesh();
    }

    const bool added = !system->m_nodes.contains(node);
    if (added) {
        system->m_nodes.append(node);
        if (qobject_cast<NavigationObstacle *>(node))
            system->m_obstacleNodes.insert(node);
    }
    if (rebuild)
        connect(node, &NavigationNode::needsRebuild, system, &NavigationSystem::nodeChanged, Qt::UniqueConnection);
    if (rebuild && added)
        system->nodeChanged(node);

    node->init();
}

void NavigationSystem::deregisterNode(NavigationNode *node)
{
    if (!node)
        return;

    const bool rebuild = node->needsNavMeshRebuild();
    for (auto *system : std::as_const(systemManager.systems)) {
        const bool removed = system->m_nodes.removeAll(node) > 0;
        if (!removed)
            continue;
        disconnect(node, &NavigationNode::needsRebuild, system, &NavigationSystem::nodeChanged);
        if (system->m_obstacleNodes.remove(node))
            system->updateObstacles();
        else if (rebuild)
            system->updateNavMesh();
    }
    systemManager.orphans.removeAll(node);
}

static void setFilter(dtQueryFilter *filter, int includeFlags, int excludeFlags, const QList<qreal> &areaCosts)
{
    filter->setIncludeFlags(static_cast<unsigned short>(includeFlags));
    filter->setExcludeFlags(static_cast<unsigned short>(excludeFlags));
    for (int area = 0; area < DT_MAX_AREAS; ++area)
        filter->setAreaCost(area, area < areaCosts.size() ? float(areaCosts.at(area)) : 1.0f);
}

static bool openQuery(const dtNavMesh *mesh, dtNavMeshQuery *query, dtQueryFilter *filter,
                      const NavigationAgentSize *agentSize, const NavigationQueryFilter *queryFilter = nullptr)
{
    if (!mesh || dtStatusFailed(query->init(mesh, 2048)))
        return false;
    if (queryFilter)
        setFilter(filter, queryFilter->includeFlags(), queryFilter->excludeFlags(), queryFilter->areaCosts());
    else if (agentSize)
        setFilter(filter, agentSize->includeFlags(), agentSize->excludeFlags(), agentSize->areaCosts());
    else
        setFilter(filter, 0x01, 0, {});
    return true;
}

static bool nearestPoly(dtNavMeshQuery &query, const dtQueryFilter &filter, const QVector3D &point,
                        const QVector3D &halfExtents, dtPolyRef *ref, float nearest[3], bool *overPoly)
{
    const float center[3] = {point.x(), point.y(), point.z()};
    const float extents[3] = {halfExtents.x(), halfExtents.y(), halfExtents.z()};
    return !dtStatusFailed(query.findNearestPoly(center, extents, &filter, ref, nearest, overPoly))
            && *ref != 0;
}

WallHitResult NavigationSystem::findDistanceToWall(NavigationAgentSize *agentSize, qulonglong startRef,
                                                   const QVector3D &center, float maxRadius,
                                                   NavigationQueryFilter *queryFilter) const
{
    if (!startRef || maxRadius < 0.0f)
        return {};

    dtNavMeshQuery query;
    dtQueryFilter filter;
    if (!openQuery(navMeshFor(agentSize), &query, &filter, agentSize, queryFilter))
        return {};

    const float position[3] = {center.x(), center.y(), center.z()};
    float distance = 0.0f;
    float hit[3];
    float normal[3];
    if (dtStatusFailed(query.findDistanceToWall(dtPolyRef(startRef), position, maxRadius, &filter, &distance, hit,
                                                normal))) {
        return {};
    }
    return WallHitResult(distance, QVector3D(hit[0], hit[1], hit[2]), QVector3D(normal[0], normal[1], normal[2]));
}

NeighbourhoodResult NavigationSystem::findLocalNeighbourhood(NavigationAgentSize *agentSize, qulonglong startRef,
                                                             const QVector3D &center, float radius, int maxResult,
                                                             NavigationQueryFilter *queryFilter) const
{
    if (!startRef || radius < 0.0f || maxResult < 1)
        return {};

    dtNavMeshQuery query;
    dtQueryFilter filter;
    if (!openQuery(navMeshFor(agentSize), &query, &filter, agentSize, queryFilter))
        return {};

    const float position[3] = {center.x(), center.y(), center.z()};
    QVector<dtPolyRef> resultRefs(maxResult);
    QVector<dtPolyRef> resultParents(maxResult);
    int resultCount = 0;
    if (dtStatusFailed(query.findLocalNeighbourhood(dtPolyRef(startRef), position, radius, &filter, resultRefs.data(),
                                                    resultParents.data(), &resultCount, maxResult))
        || resultCount == 0) {
        return {};
    }

    QList<qulonglong> refs;
    QList<qulonglong> parents;
    refs.reserve(resultCount);
    parents.reserve(resultCount);
    for (int i = 0; i < resultCount; ++i) {
        refs.append(qulonglong(resultRefs.at(i)));
        parents.append(qulonglong(resultParents.at(i)));
    }
    return NeighbourhoodResult(std::move(refs), std::move(parents));
}

NearestPolyResult NavigationSystem::findNearestPoly(NavigationAgentSize *agentSize, const QVector3D &point,
                                                     const QVector3D &extents, NavigationQueryFilter *queryFilter) const
{
    dtNavMeshQuery query;
    dtQueryFilter filter;
    if (!openQuery(navMeshFor(agentSize), &query, &filter, agentSize, queryFilter))
        return {};

    dtPolyRef ref = 0;
    float nearest[3];
    bool overPoly = false;
    if (!nearestPoly(query, filter, point, extents * 0.5f, &ref, nearest, &overPoly))
        return {};

    return NearestPolyResult(QVector3D(nearest[0], nearest[1], nearest[2]), qulonglong(ref), overPoly);
}

PathResult NavigationSystem::findPath(NavigationAgentSize *agentSize, qulonglong startRef, qulonglong endRef,
                                      const QVector3D &startPos, const QVector3D &endPos, int maxPolys,
                                      NavigationQueryFilter *queryFilter) const
{
    dtNavMeshQuery query;
    dtQueryFilter filter;
    if (!startRef || !endRef || maxPolys < 1
        || !openQuery(navMeshFor(agentSize), &query, &filter, agentSize, queryFilter))
        return {};

    const float start[3] = {startPos.x(), startPos.y(), startPos.z()};
    const float end[3] = {endPos.x(), endPos.y(), endPos.z()};
    QVector<dtPolyRef> polys(maxPolys);
    int polyCount = 0;
    const auto status = query.findPath(dtPolyRef(startRef), dtPolyRef(endRef), start, end, &filter,
                                       polys.data(), &polyCount, maxPolys);
    if (dtStatusFailed(status) || polyCount == 0)
        return {};

    QList<qulonglong> refs;
    refs.reserve(polyCount);
    for (int i = 0; i < polyCount; ++i)
        refs.append(qulonglong(polys.at(i)));
    return PathResult(std::move(refs), status & DT_PARTIAL_RESULT);
}

AroundResult NavigationSystem::findPolysAroundCircle(NavigationAgentSize *agentSize, qulonglong startRef,
                                                     const QVector3D &center, float radius, int maxResult,
                                                     NavigationQueryFilter *queryFilter) const
{
    if (!startRef || radius < 0.0f || maxResult < 1)
        return {};

    dtNavMeshQuery query;
    dtQueryFilter filter;
    if (!openQuery(navMeshFor(agentSize), &query, &filter, agentSize, queryFilter))
        return {};

    const float position[3] = {center.x(), center.y(), center.z()};
    QVector<dtPolyRef> resultRefs(maxResult);
    QVector<dtPolyRef> resultParents(maxResult);
    QVector<float> resultCosts(maxResult);
    int resultCount = 0;
    if (dtStatusFailed(query.findPolysAroundCircle(dtPolyRef(startRef), position, radius, &filter, resultRefs.data(),
                                                   resultParents.data(), resultCosts.data(), &resultCount, maxResult))
        || resultCount == 0) {
        return {};
    }

    QList<qulonglong> refs;
    QList<qulonglong> parents;
    QList<float> costs;
    refs.reserve(resultCount);
    parents.reserve(resultCount);
    costs.reserve(resultCount);
    for (int i = 0; i < resultCount; ++i) {
        refs.append(qulonglong(resultRefs.at(i)));
        parents.append(qulonglong(resultParents.at(i)));
        costs.append(resultCosts.at(i));
    }
    return AroundResult(std::move(refs), std::move(parents), std::move(costs));
}

AroundResult NavigationSystem::findPolysAroundShape(NavigationAgentSize *agentSize, qulonglong startRef,
                                                    const QList<QVector3D> &vertices, int maxResult,
                                                    NavigationQueryFilter *queryFilter) const
{
    if (!startRef || vertices.size() < 3 || maxResult < 1)
        return {};

    dtNavMeshQuery query;
    dtQueryFilter filter;
    if (!openQuery(navMeshFor(agentSize), &query, &filter, agentSize, queryFilter))
        return {};

    QVector<float> verts;
    verts.reserve(vertices.size() * 3);
    for (const auto &vertex : vertices) {
        verts.append(vertex.x());
        verts.append(vertex.y());
        verts.append(vertex.z());
    }

    QVector<dtPolyRef> resultRefs(maxResult);
    QVector<dtPolyRef> resultParents(maxResult);
    QVector<float> resultCosts(maxResult);
    int resultCount = 0;
    if (dtStatusFailed(query.findPolysAroundShape(dtPolyRef(startRef), verts.constData(), int(vertices.size()),
                                                  &filter, resultRefs.data(), resultParents.data(), resultCosts.data(),
                                                  &resultCount, maxResult))
        || resultCount == 0) {
        return {};
    }

    QList<qulonglong> refs;
    QList<qulonglong> parents;
    QList<float> costs;
    refs.reserve(resultCount);
    parents.reserve(resultCount);
    costs.reserve(resultCount);
    for (int i = 0; i < resultCount; ++i) {
        refs.append(qulonglong(resultRefs.at(i)));
        parents.append(qulonglong(resultParents.at(i)));
        costs.append(resultCosts.at(i));
    }
    return AroundResult(std::move(refs), std::move(parents), std::move(costs));
}

static float navigationRandom()
{
    return float(QRandomGenerator::global()->generateDouble());
}

QVariantMap NavigationSystem::findRandomPoint(NavigationAgentSize *agentSize, NavigationQueryFilter *queryFilter) const
{
    dtNavMeshQuery query;
    dtQueryFilter filter;
    if (!openQuery(navMeshFor(agentSize), &query, &filter, agentSize, queryFilter))
        return {};

    dtPolyRef ref = 0;
    float point[3];
    if (dtStatusFailed(query.findRandomPoint(&filter, navigationRandom, &ref, point)) || !ref)
        return {};

    QVariantMap result;
    result.insert(QStringLiteral("position"), QVector3D(point[0], point[1], point[2]));
    result.insert(QStringLiteral("ref"), qulonglong(ref));
    return result;
}

QVariantMap NavigationSystem::findRandomPointAroundCircle(NavigationAgentSize *agentSize, qulonglong startRef,
                                                          const QVector3D &center, float maxRadius,
                                                          NavigationQueryFilter *queryFilter) const
{
    if (!startRef || maxRadius < 0.0f)
        return {};

    dtNavMeshQuery query;
    dtQueryFilter filter;
    if (!openQuery(navMeshFor(agentSize), &query, &filter, agentSize, queryFilter))
        return {};

    const float position[3] = {center.x(), center.y(), center.z()};
    dtPolyRef ref = 0;
    float point[3];
    if (dtStatusFailed(query.findRandomPointAroundCircle(dtPolyRef(startRef), position, maxRadius, &filter,
                                                         navigationRandom, &ref, point))
        || !ref) {
        return {};
    }

    QVariantMap result;
    result.insert(QStringLiteral("position"), QVector3D(point[0], point[1], point[2]));
    result.insert(QStringLiteral("ref"), qulonglong(ref));
    return result;
}

StraightPathResult NavigationSystem::findStraightPath(NavigationAgentSize *agentSize, const QVector3D &startPos,
                                                       const QVector3D &endPos,
                                                       const QList<qulonglong> &path) const
{
    if (path.isEmpty() || path.size() > 256)
        return {};

    dtNavMeshQuery query;
    dtQueryFilter filter;
    if (!openQuery(navMeshFor(agentSize), &query, &filter, agentSize))
        return {};

    dtPolyRef polys[256];
    const int polyCount = path.size();
    for (int i = 0; i < polyCount; ++i)
        polys[i] = dtPolyRef(path.at(i));

    const float start[3] = {startPos.x(), startPos.y(), startPos.z()};
    const float end[3] = {endPos.x(), endPos.y(), endPos.z()};
    float straightPath[256 * 3];
    unsigned char straightFlags[256];
    dtPolyRef straightRefs[256];
    int straightCount = 0;
    if (dtStatusFailed(query.findStraightPath(start, end, polys, polyCount, straightPath, straightFlags, straightRefs,
                                               &straightCount, 256))
        || straightCount == 0) {
        return {};
    }

    QList<QVector3D> points;
    QList<int> flags;
    QList<qulonglong> refs;
    points.reserve(straightCount);
    flags.reserve(straightCount);
    refs.reserve(straightCount);
    for (int i = 0; i < straightCount; ++i) {
        points.append(QVector3D(straightPath[i * 3], straightPath[i * 3 + 1], straightPath[i * 3 + 2]));
        flags.append(int(straightFlags[i]));
        refs.append(qulonglong(straightRefs[i]));
    }
    return StraightPathResult(std::move(points), std::move(flags), std::move(refs));
}

ClosestPointResult NavigationSystem::getClosestPointOnPoly(NavigationAgentSize *agentSize, qulonglong ref,
                                                            const QVector3D &pos) const
{
    if (!ref)
        return {};

    dtNavMeshQuery query;
    dtQueryFilter filter;
    if (!openQuery(navMeshFor(agentSize), &query, &filter, agentSize))
        return {};

    const float point[3] = {pos.x(), pos.y(), pos.z()};
    float closest[3];
    bool overPoly = false;
    if (dtStatusFailed(query.closestPointOnPoly(dtPolyRef(ref), point, closest, &overPoly)))
        return {};
    return ClosestPointResult(QVector3D(closest[0], closest[1], closest[2]), overPoly);
}

ClosestPointResult NavigationSystem::getClosestPointOnPolyBoundary(NavigationAgentSize *agentSize, qulonglong ref,
                                                                    const QVector3D &pos) const
{
    if (!ref)
        return {};

    dtNavMeshQuery query;
    dtQueryFilter filter;
    if (!openQuery(navMeshFor(agentSize), &query, &filter, agentSize))
        return {};

    const float point[3] = {pos.x(), pos.y(), pos.z()};
    float closest[3];
    if (dtStatusFailed(query.closestPointOnPolyBoundary(dtPolyRef(ref), point, closest)))
        return {};
    const bool overPoly = closest[0] == pos.x() && closest[2] == pos.z();
    return ClosestPointResult(QVector3D(closest[0], closest[1], closest[2]), overPoly);
}

QVariant NavigationSystem::getPolyHeight(NavigationAgentSize *agentSize, qulonglong ref,
                                          const QVector3D &pos) const
{
    if (!ref)
        return {};

    dtNavMeshQuery query;
    dtQueryFilter filter;
    if (!openQuery(navMeshFor(agentSize), &query, &filter, agentSize))
        return {};

    const float point[3] = {pos.x(), pos.y(), pos.z()};
    float height = 0.f;
    if (dtStatusFailed(query.getPolyHeight(dtPolyRef(ref), point, &height)))
        return {};
    return height;
}

QVariant NavigationSystem::getPolyArea(NavigationAgentSize *agentSize, qulonglong ref) const
{
    const auto *mesh = navMeshFor(agentSize);
    unsigned char area = 0;
    if (!ref || !mesh || dtStatusFailed(mesh->getPolyArea(dtPolyRef(ref), &area)))
        return {};
    return int(area);
}

QVariant NavigationSystem::getPolyFlags(NavigationAgentSize *agentSize, qulonglong ref) const
{
    const auto *mesh = navMeshFor(agentSize);
    unsigned short flags = 0;
    if (!ref || !mesh || dtStatusFailed(mesh->getPolyFlags(dtPolyRef(ref), &flags)))
        return {};
    return int(flags);
}

QVariantMap NavigationSystem::moveAlongSurface(NavigationAgentSize *agentSize, qulonglong startRef,
                                                const QVector3D &startPos, const QVector3D &endPos,
                                                int maxVisited, NavigationQueryFilter *queryFilter) const
{
    if (!startRef || maxVisited <= 0)
        return {};

    dtNavMeshQuery query;
    dtQueryFilter filter;
    if (!openQuery(navMeshFor(agentSize), &query, &filter, agentSize, queryFilter))
        return {};

    const float start[3] = {startPos.x(), startPos.y(), startPos.z()};
    const float end[3] = {endPos.x(), endPos.y(), endPos.z()};
    float result[3];
    QVector<dtPolyRef> visited(maxVisited);
    int visitedCount = 0;
    if (dtStatusFailed(query.moveAlongSurface(dtPolyRef(startRef), start, end, &filter, result, visited.data(),
                                               &visitedCount, maxVisited))
        || visitedCount <= 0) {
        return {};
    }

    QVariantList visitedRefs;
    visitedRefs.reserve(visitedCount);
    for (int i = 0; i < visitedCount; ++i)
        visitedRefs.append(qulonglong(visited[i]));

    QVariantMap moved;
    moved.insert(QStringLiteral("position"), QVector3D(result[0], result[1], result[2]));
    moved.insert(QStringLiteral("visited"), visitedRefs);
    return moved;
}

RaycastResult NavigationSystem::raycast(NavigationAgentSize *agentSize, qulonglong startRef,
                                        const QVector3D &startPos, const QVector3D &endPos, int maxPath,
                                        NavigationQueryFilter *queryFilter) const
{
    if (!startRef || maxPath < 1)
        return {};

    dtNavMeshQuery query;
    dtQueryFilter filter;
    if (!openQuery(navMeshFor(agentSize), &query, &filter, agentSize, queryFilter))
        return {};

    const float start[3] = {startPos.x(), startPos.y(), startPos.z()};
    const float end[3] = {endPos.x(), endPos.y(), endPos.z()};
    float t = 1.0f;
    float normal[3] = {};
    QVector<dtPolyRef> visited(maxPath);
    int pathCount = 0;
    if (dtStatusFailed(query.raycast(dtPolyRef(startRef), start, end, &filter, &t, normal, visited.data(), &pathCount,
                                     maxPath))) {
        return {};
    }

    const bool hit = t <= 1.0f;
    const float clamped = hit ? t : 1.0f;
    QList<qulonglong> refs;
    refs.reserve(pathCount);
    for (int i = 0; i < pathCount; ++i)
        refs.append(qulonglong(visited.at(i)));
    return RaycastResult(hit, clamped, startPos + (endPos - startPos) * clamped,
                         hit ? QVector3D(normal[0], normal[1], normal[2]) : QVector3D(), std::move(refs));
}

QQuick3DNode *NavigationSystem::nodeRoot() const
{
    return m_scene ? m_scene.data() : m_viewport.data();
}

void NavigationSystem::matchOrphanNodes()
{
    if (systemManager.orphans.isEmpty())
        return;

    qsizetype count = systemManager.orphans.size();
    qsizetype index = 0;
    bool meshesChanged = false;
    bool obstaclesChanged = false;
    while (index < count) {
        auto *node = systemManager.orphans.at(index);
        if (getSystem(node) != this) {
            ++index;
            continue;
        }

        const bool rebuild = node->needsNavMeshRebuild();
        if (!m_nodes.contains(node)) {
            m_nodes.append(node);
            if (qobject_cast<NavigationObstacle *>(node)) {
                m_obstacleNodes.insert(node);
                obstaclesChanged = true;
            } else if (rebuild) {
                meshesChanged = true;
            }
        }
        if (rebuild)
            connect(node, &NavigationNode::needsRebuild, this, &NavigationSystem::nodeChanged, Qt::UniqueConnection);
        node->init();
        systemManager.orphans.removeAt(index);
        --count;
    }
    if (meshesChanged)
        updateNavMesh();
    if (obstaclesChanged)
        updateObstacles();
}

void NavigationSystem::findNavigationNodes()
{
    auto *root = nodeRoot();
    if (!root)
        return;

    QList<QQuick3DObject *> children = root->childItems();
    while (!children.isEmpty()) {
        auto *child = children.takeFirst();
        if (auto *node = qobject_cast<NavigationNode *>(child))
            registerNode(node);
        children.append(child->childItems());
    }
}

void NavigationSystem::setStatus(Status status)
{
    if (m_status == status)
        return;

    m_status = status;
    emit statusChanged();
}

const dtNavMesh *NavigationSystem::navMeshFor(const NavigationAgentSize *agentSize) const
{
    if (!agentSize)
        return nullptr;

    for (const auto &slot : m_agentMeshes) {
        if (slot.size == agentSize)
            return slot.mesh;
    }
    return nullptr;
}

NavigationSystem::AgentMesh *NavigationSystem::agentMeshFor(CrowdAgent *agent)
{
    if (!agent || m_agentMeshes.isEmpty())
        return nullptr;
    if (!agent->agentSize())
        return &m_agentMeshes.first();

    for (auto &slot : m_agentMeshes) {
        if (slot.size == agent->agentSize())
            return &slot;
    }

    qCWarning(lcQuick3dRecastNavigation) << "CrowdAgent agentSize is not part of NavigationSystem.agentSizes";
    return nullptr;
}

void NavigationSystem::freeAgentMeshes(QList<AgentMesh> &meshes)
{
    for (auto &slot : meshes) {
        dtFreeCrowd(slot.crowd);
        slot.crowd = nullptr;
        dtFreeNavMesh(slot.mesh);
        slot.mesh = nullptr;
    }
    meshes.clear();
}

static bool triangleOverlapsBounds(const float *vertices, int i0, int i1, int i2, const float *boundsMin,
                                   const float *boundsMax)
{
    const auto *v0 = vertices + i0 * 3;
    const auto *v1 = vertices + i1 * 3;
    const auto *v2 = vertices + i2 * 3;
    const float minX = qMin(v0[0], qMin(v1[0], v2[0]));
    const float maxX = qMax(v0[0], qMax(v1[0], v2[0]));
    const float minZ = qMin(v0[2], qMin(v1[2], v2[2]));
    const float maxZ = qMax(v0[2], qMax(v1[2], v2[2]));
    return minX <= boundsMax[0] && maxX >= boundsMin[0] && minZ <= boundsMax[2] && maxZ >= boundsMin[2];
}

static quint32 surfaceKind(int area, int flags)
{
    return (quint32(area) << 16) | quint32(flags & 0xffff);
}

static int kindIndex(QVector<quint32> &kinds, quint32 kind)
{
    for (int candidate = 1; candidate < kinds.size(); ++candidate) {
        if (kinds.at(candidate) == kind)
            return candidate;
    }
    if (kinds.size() >= RC_WALKABLE_AREA)
        return 0;
    kinds.append(kind);
    return int(kinds.size()) - 1;
}

static void volumeBounds(const NavigationObstacleVolume &volume, float *min, float *max)
{
    switch (volume.shape) {
    case NavigationObstacleVolume::Cylinder:
        min[0] = volume.position[0] - volume.radius;
        min[1] = volume.position[1];
        min[2] = volume.position[2] - volume.radius;
        max[0] = volume.position[0] + volume.radius;
        max[1] = volume.position[1] + volume.height;
        max[2] = volume.position[2] + volume.radius;
        break;
    case NavigationObstacleVolume::Box:
        for (int i = 0; i < 3; ++i) {
            min[i] = volume.position[i] - volume.halfExtents[i];
            max[i] = volume.position[i] + volume.halfExtents[i];
        }
        break;
    case NavigationObstacleVolume::OrientedBox:
        rcVcopy(min, volume.polygon);
        rcVcopy(max, volume.polygon);
        for (int i = 1; i < 4; ++i) {
            rcVmin(min, &volume.polygon[i * 3]);
            rcVmax(max, &volume.polygon[i * 3]);
        }
        min[1] = volume.minY;
        max[1] = volume.maxY;
        break;
    case NavigationObstacleVolume::Mesh:
        rcVcopy(min, volume.boundsMin);
        rcVcopy(max, volume.boundsMax);
        break;
    }
}

static float polygonDistance(const float *polygon, int vertexCount, float x, float z)
{
    int sign = 0;
    bool inside = true;
    float nearest = std::numeric_limits<float>::max();
    for (int i = 0; i < vertexCount; ++i) {
        const float *a = &polygon[i * 3];
        const float *b = &polygon[((i + 1) % vertexCount) * 3];
        const float edgeX = b[0] - a[0];
        const float edgeZ = b[2] - a[2];
        const float cross = edgeX * (z - a[2]) - edgeZ * (x - a[0]);
        const int side = cross > 0.0f ? 1 : (cross < 0.0f ? -1 : 0);
        if (side && !sign)
            sign = side;
        else if (side && side != sign)
            inside = false;
        const float lengthSq = edgeX * edgeX + edgeZ * edgeZ;
        const float t = lengthSq > 0.0f
                ? qBound(0.0f, ((x - a[0]) * edgeX + (z - a[2]) * edgeZ) / lengthSq, 1.0f)
                : 0.0f;
        const float dx = a[0] + edgeX * t - x;
        const float dz = a[2] + edgeZ * t - z;
        nearest = qMin(nearest, qSqrt(dx * dx + dz * dz));
    }
    return inside && sign ? 0.0f : nearest;
}

static bool columnRange(const NavigationObstacleVolume &volume, float x, float z, float radius, float *low,
                        float *high)
{
    if (volume.shape == NavigationObstacleVolume::Mesh) {
        bool found = false;
        const auto &triangles = *volume.triangles;
        for (qsizetype i = 0; i + 9 <= triangles.size(); i += 9) {
            const float *triangle = triangles.constData() + i;
            if (polygonDistance(triangle, 3, x, z) > radius)
                continue;
            const float bottom = qMin(triangle[1], qMin(triangle[4], triangle[7]));
            const float top = qMax(triangle[1], qMax(triangle[4], triangle[7]));
            *low = found ? qMin(*low, bottom) : bottom;
            *high = found ? qMax(*high, top) : top;
            found = true;
        }
        return found;
    }

    float distance = 0.0f;
    switch (volume.shape) {
    case NavigationObstacleVolume::Cylinder: {
        const float dx = x - volume.position[0];
        const float dz = z - volume.position[2];
        distance = qMax(0.0f, qSqrt(dx * dx + dz * dz) - volume.radius);
        break;
    }
    case NavigationObstacleVolume::Box: {
        const float dx = qMax(0.0f, qAbs(x - volume.position[0]) - volume.halfExtents[0]);
        const float dz = qMax(0.0f, qAbs(z - volume.position[2]) - volume.halfExtents[2]);
        distance = qSqrt(dx * dx + dz * dz);
        break;
    }
    case NavigationObstacleVolume::OrientedBox:
        distance = polygonDistance(volume.polygon, 4, x, z);
        break;
    case NavigationObstacleVolume::Mesh:
        break;
    }
    if (distance > radius)
        return false;
    float min[3];
    float max[3];
    volumeBounds(volume, min, max);
    *low = min[1];
    *high = max[1];
    return true;
}

static bool markVolume(rcCompactHeightfield &heightfield, const NavigationObstacleVolume &volume, float radius,
                       float below, QVector<quint32> *kinds)
{
    float min[3];
    float max[3];
    volumeBounds(volume, min, max);
    const int minX = qMax(0, int((min[0] - radius - heightfield.bmin[0]) / heightfield.cs));
    const int maxX = qMin(heightfield.width - 1, int((max[0] + radius - heightfield.bmin[0]) / heightfield.cs));
    const int minZ = qMax(0, int((min[2] - radius - heightfield.bmin[2]) / heightfield.cs));
    const int maxZ = qMin(heightfield.height - 1, int((max[2] + radius - heightfield.bmin[2]) / heightfield.cs));

    for (int z = minZ; z <= maxZ; ++z) {
        for (int x = minX; x <= maxX; ++x) {
            const float pointX = heightfield.bmin[0] + (float(x) + 0.5f) * heightfield.cs;
            const float pointZ = heightfield.bmin[2] + (float(z) + 0.5f) * heightfield.cs;
            float low = 0.0f;
            float high = 0.0f;
            if (!columnRange(volume, pointX, pointZ, radius, &low, &high))
                continue;
            const rcCompactCell &cell = heightfield.cells[x + z * heightfield.width];
            for (int i = int(cell.index); i < int(cell.index + cell.count); ++i) {
                const unsigned char area = heightfield.areas[i];
                if (area == RC_NULL_AREA)
                    continue;
                const float floor = heightfield.bmin[1] + float(heightfield.spans[i].y) * heightfield.ch;
                if (floor > high || floor + below < low)
                    continue;
                if (!kinds) {
                    heightfield.areas[i] = RC_NULL_AREA;
                    continue;
                }
                const quint32 kind = area < kinds->size() ? kinds->at(area) : 0;
                const int surfaceArea = volume.area >= 0 ? volume.area : int(kind >> 16);
                const int marked = kindIndex(*kinds, surfaceKind(surfaceArea, int(kind & 0xffff) | volume.flags));
                if (!marked)
                    return false;
                heightfield.areas[i] = static_cast<unsigned char>(marked);
            }
        }
    }
    return true;
}

static bool buildNavigationTile(const float *vertices, int vertexCount, const int *triangles, int triangleCount,
                                const quint32 *triangleKinds, const rcConfig &baseConfig, int tileX, int tileY,
                                const float *tileMin, const float *tileMax, float agentHeight, float agentRadius,
                                float agentMaxClimb, const QVector<NavigationObstacleVolume> &obstacles,
                                unsigned char **navData, int *navDataSize, QString *error)
{
    *navData = nullptr;
    *navDataSize = 0;

    auto config = baseConfig;
    config.width = config.tileSize + config.borderSize * 2;
    config.height = config.tileSize + config.borderSize * 2;
    rcVcopy(config.bmin, tileMin);
    rcVcopy(config.bmax, tileMax);
    config.bmin[0] -= float(config.borderSize) * config.cs;
    config.bmin[2] -= float(config.borderSize) * config.cs;
    config.bmax[0] += float(config.borderSize) * config.cs;
    config.bmax[2] += float(config.borderSize) * config.cs;

    QVector<int> tileTriangles;
    QVector<quint32> tileKinds;
    tileTriangles.reserve(triangleCount * 3);
    tileKinds.reserve(triangleCount);
    for (int triangle = 0; triangle < triangleCount; ++triangle) {
        const int i0 = triangles[triangle * 3];
        const int i1 = triangles[triangle * 3 + 1];
        const int i2 = triangles[triangle * 3 + 2];
        if (i0 < 0 || i1 < 0 || i2 < 0 || i0 >= vertexCount || i1 >= vertexCount || i2 >= vertexCount)
            continue;
        if (!triangleOverlapsBounds(vertices, i0, i1, i2, config.bmin, config.bmax))
            continue;
        tileTriangles.append(i0);
        tileTriangles.append(i1);
        tileTriangles.append(i2);
        tileKinds.append(triangleKinds ? triangleKinds[triangle] : surfaceKind(0, 0x01));
    }
    if (tileTriangles.isEmpty())
        return true;

    struct RecastBuild
    {
        unsigned char *triAreas = nullptr;
        rcHeightfield *heightfield = nullptr;
        rcCompactHeightfield *compactHeightfield = nullptr;
        rcContourSet *contourSet = nullptr;
        rcPolyMesh *polyMesh = nullptr;
        rcPolyMeshDetail *detailMesh = nullptr;

        ~RecastBuild()
        {
            delete[] triAreas;
            rcFreeHeightField(heightfield);
            rcFreeCompactHeightfield(compactHeightfield);
            rcFreeContourSet(contourSet);
            rcFreePolyMesh(polyMesh);
            rcFreePolyMeshDetail(detailMesh);
        }
    } build;

    rcContext context;
    build.heightfield = rcAllocHeightfield();
    if (!build.heightfield
        || !rcCreateHeightfield(&context, *build.heightfield, config.width, config.height, config.bmin, config.bmax,
                                config.cs, config.ch)) {
        *error = QStringLiteral("Could not create the navigation heightfield");
        return false;
    }

    const int tileTriangleCount = tileTriangles.size() / 3;
    build.triAreas = new unsigned char[tileTriangleCount];
    std::memset(build.triAreas, 0, size_t(tileTriangleCount));
    rcMarkWalkableTriangles(&context, config.walkableSlopeAngle, vertices, vertexCount, tileTriangles.constData(),
                            tileTriangleCount, build.triAreas);
    // 0 is empty, 63 is walkable, the others are area and flags pairs
    QVector<quint32> kinds(1, 0);
    for (int i = 0; i < tileTriangleCount; ++i) {
        if (build.triAreas[i] == RC_NULL_AREA)
            continue;
        const int area = kindIndex(kinds, tileKinds.at(i));
        if (!area) {
            *error = QStringLiteral("Navigation tile has too many different areas and flags");
            return false;
        }
        build.triAreas[i] = static_cast<unsigned char>(area);
    }
    if (!rcRasterizeTriangles(&context, vertices, vertexCount, tileTriangles.constData(), build.triAreas,
                              tileTriangleCount, *build.heightfield, config.walkableClimb)) {
        *error = QStringLiteral("Could not rasterize navigation triangles");
        return false;
    }

    rcFilterLowHangingWalkableObstacles(&context, config.walkableClimb, *build.heightfield);
    rcFilterLedgeSpans(&context, config.walkableHeight, config.walkableClimb, *build.heightfield);
    rcFilterWalkableLowHeightSpans(&context, config.walkableHeight, *build.heightfield);
    if (rcGetHeightFieldSpanCount(&context, *build.heightfield) == 0)
        return true;

    build.compactHeightfield = rcAllocCompactHeightfield();
    if (!build.compactHeightfield
        || !rcBuildCompactHeightfield(&context, config.walkableHeight, config.walkableClimb, *build.heightfield,
                                      *build.compactHeightfield)) {
        *error = QStringLiteral("Could not partition the navigation heightfield");
        return false;
    }
    for (const auto &volume : obstacles) {
        if (volume.marks())
            continue;
        if (volume.shape == NavigationObstacleVolume::Cylinder) {
            rcMarkCylinderArea(&context, volume.position, volume.radius, volume.height, RC_NULL_AREA,
                               *build.compactHeightfield);
            continue;
        }
        if (volume.shape == NavigationObstacleVolume::OrientedBox) {
            rcMarkConvexPolyArea(&context, volume.polygon, 4, volume.minY, volume.maxY, RC_NULL_AREA,
                                 *build.compactHeightfield);
            continue;
        }
        if (volume.shape == NavigationObstacleVolume::Mesh) {
            markVolume(*build.compactHeightfield, volume, 0.0f, 0.0f, nullptr);
            continue;
        }
        const float boxMin[3] = {volume.position[0] - volume.halfExtents[0],
                                 volume.position[1] - volume.halfExtents[1],
                                 volume.position[2] - volume.halfExtents[2]};
        const float boxMax[3] = {volume.position[0] + volume.halfExtents[0],
                                 volume.position[1] + volume.halfExtents[1],
                                 volume.position[2] + volume.halfExtents[2]};
        rcMarkBoxArea(&context, boxMin, boxMax, RC_NULL_AREA, *build.compactHeightfield);
    }
    if (!rcErodeWalkableArea(&context, config.walkableRadius, *build.compactHeightfield)) {
        *error = QStringLiteral("Could not partition the navigation heightfield");
        return false;
    }
    for (const auto &volume : obstacles) {
        if (volume.marks()
            && !markVolume(*build.compactHeightfield, volume, agentRadius, agentHeight, &kinds)) {
            *error = QStringLiteral("Navigation tile has too many different areas and flags");
            return false;
        }
    }
    if (!rcBuildDistanceField(&context, *build.compactHeightfield)
        || !rcBuildRegions(&context, *build.compactHeightfield, config.borderSize, config.minRegionArea,
                           config.mergeRegionArea)) {
        *error = QStringLiteral("Could not partition the navigation heightfield");
        return false;
    }

    build.contourSet = rcAllocContourSet();
    if (!build.contourSet
        || !rcBuildContours(&context, *build.compactHeightfield, config.maxSimplificationError, config.maxEdgeLen,
                            *build.contourSet)) {
        *error = QStringLiteral("Could not build navigation contours");
        return false;
    }
    if (build.contourSet->nconts == 0)
        return true;

    build.polyMesh = rcAllocPolyMesh();
    if (!build.polyMesh || !rcBuildPolyMesh(&context, *build.contourSet, config.maxVertsPerPoly, *build.polyMesh)) {
        *error = QStringLiteral("Could not triangulate navigation contours");
        return false;
    }
    if (build.polyMesh->npolys == 0)
        return true;
    if (build.polyMesh->nverts >= 0xffff) {
        *error = QStringLiteral("Navigation tile has too many vertices");
        return false;
    }

    build.detailMesh = rcAllocPolyMeshDetail();
    if (!build.detailMesh
        || !rcBuildPolyMeshDetail(&context, *build.polyMesh, *build.compactHeightfield, config.detailSampleDist,
                                  config.detailSampleMaxError, *build.detailMesh)) {
        *error = QStringLiteral("Could not build the navigation detail mesh");
        return false;
    }

    for (int i = 0; i < build.polyMesh->npolys; ++i) {
        const unsigned char area = build.polyMesh->areas[i];
        const quint32 kind = area < kinds.size() ? kinds.at(area) : 0;
        build.polyMesh->areas[i] = static_cast<unsigned char>(kind >> 16);
        build.polyMesh->flags[i] = static_cast<unsigned short>(kind & 0xffff);
    }

    dtNavMeshCreateParams params;
    std::memset(&params, 0, sizeof(params));
    params.verts = build.polyMesh->verts;
    params.vertCount = build.polyMesh->nverts;
    params.polys = build.polyMesh->polys;
    params.polyAreas = build.polyMesh->areas;
    params.polyFlags = build.polyMesh->flags;
    params.polyCount = build.polyMesh->npolys;
    params.nvp = build.polyMesh->nvp;
    params.detailMeshes = build.detailMesh->meshes;
    params.detailVerts = build.detailMesh->verts;
    params.detailVertsCount = build.detailMesh->nverts;
    params.detailTris = build.detailMesh->tris;
    params.detailTriCount = build.detailMesh->ntris;
    params.walkableHeight = agentHeight;
    params.walkableRadius = agentRadius;
    params.walkableClimb = agentMaxClimb;
    params.tileX = tileX;
    params.tileY = tileY;
    params.tileLayer = 0;
    rcVcopy(params.bmin, build.polyMesh->bmin);
    rcVcopy(params.bmax, build.polyMesh->bmax);
    params.cs = config.cs;
    params.ch = config.ch;
    params.buildBvTree = true;

    if (!dtCreateNavMeshData(&params, navData, navDataSize)) {
        *error = QStringLiteral("Could not build Detour navigation data");
        return false;
    }
    return true;
}

bool NavigationSystem::makeConfig(const BuildInput &input, float agentHeight, float agentRadius, rcConfig *config,
                                  QString *error)
{
    constexpr float edgeMaxLength = 12.0f;
    constexpr float edgeMaxError = 1.3f;
    constexpr float regionMinSize = 8.0f;
    constexpr float regionMergeSize = 20.0f;
    constexpr int vertsPerPoly = 6;
    constexpr float detailSampleDistance = 6.0f;
    constexpr float detailSampleMaxError = 1.0f;

    std::memset(config, 0, sizeof(*config));
    config->cs = input.cellSize;
    config->ch = input.cellHeight;
    config->walkableSlopeAngle = input.agentMaxSlope;
    config->walkableHeight = qCeil(agentHeight / config->ch);
    config->walkableClimb = qFloor(input.agentMaxClimb / config->ch);
    config->walkableRadius = qCeil(agentRadius / config->cs);
    config->maxEdgeLen = qCeil(edgeMaxLength / config->cs);
    config->maxSimplificationError = edgeMaxError;
    config->minRegionArea = int(regionMinSize * regionMinSize);
    config->mergeRegionArea = int(regionMergeSize * regionMergeSize);
    config->maxVertsPerPoly = vertsPerPoly;
    if (config->maxVertsPerPoly > DT_VERTS_PER_POLYGON) {
        *error = QStringLiteral("Navigation polygon vertex count exceeds Detour");
        return false;
    }
    config->tileSize = input.tileSize;
    config->borderSize = config->walkableRadius + 3;
    config->detailSampleDist = detailSampleDistance < 0.9f ? 0.0f : config->cs * detailSampleDistance;
    config->detailSampleMaxError = config->ch * detailSampleMaxError;
    return true;
}

NavigationSystem::NavMeshBuild NavigationSystem::buildNavMesh(const BuildInput &input, float agentHeight,
                                                               float agentRadius)
{
    NavMeshBuild result;
    const int vertexCount = input.vertices.size() / 3;
    const int triangleCount = input.triangles.size() / 3;
    if (vertexCount < 3 || triangleCount < 1 || input.triangles.size() % 3 != 0) {
        result.error = QStringLiteral("Navigation geometry is not a triangle mesh");
        return result;
    }
    if (input.triangleKinds.size() != triangleCount) {
        result.error = QStringLiteral("Navigation triangle areas and flags do not match the geometry");
        return result;
    }
    if (input.tileSize < 1) {
        result.error = QStringLiteral("Navigation tile size must be positive");
        return result;
    }

    rcConfig config;
    if (!makeConfig(input, agentHeight, agentRadius, &config, &result.error))
        return result;

    float boundsMin[3];
    float boundsMax[3];
    rcCalcBounds(input.vertices.constData(), vertexCount, boundsMin, boundsMax);
    int gridWidth = 0;
    int gridHeight = 0;
    rcCalcGridSize(boundsMin, boundsMax, config.cs, &gridWidth, &gridHeight);
    if (gridWidth <= 0 || gridHeight <= 0) {
        result.error = QStringLiteral("Navigation geometry has an empty bounding box");
        return result;
    }

    const int tileColumns = (gridWidth + config.tileSize - 1) / config.tileSize;
    const int tileRows = (gridHeight + config.tileSize - 1) / config.tileSize;
    const int tileCount = tileColumns * tileRows;
    const unsigned int tileBits = qMin(dtIlog2(dtNextPow2(unsigned(tileCount))), 14u);
    const int maxTiles = 1 << tileBits;
    const int maxPolys = 1 << (22 - int(tileBits));
    if (tileCount > maxTiles) {
        result.error = QStringLiteral("Navigation tile size is too small for this geometry");
        return result;
    }

    auto *navMesh = dtAllocNavMesh();
    if (!navMesh) {
        result.error = QStringLiteral("Could not allocate the navigation mesh");
        return result;
    }

    dtNavMeshParams meshParams;
    std::memset(&meshParams, 0, sizeof(meshParams));
    rcVcopy(meshParams.orig, boundsMin);
    meshParams.tileWidth = float(config.tileSize) * config.cs;
    meshParams.tileHeight = float(config.tileSize) * config.cs;
    meshParams.maxTiles = maxTiles;
    meshParams.maxPolys = maxPolys;
    if (dtStatusFailed(navMesh->init(&meshParams))) {
        dtFreeNavMesh(navMesh);
        result.error = QStringLiteral("Could not initialize the navigation mesh");
        return result;
    }

    int builtTiles = 0;
    for (int tileY = 0; tileY < tileRows; ++tileY) {
        for (int tileX = 0; tileX < tileColumns; ++tileX) {
            const float tileMin[3] = {boundsMin[0] + tileX * meshParams.tileWidth, boundsMin[1],
                                      boundsMin[2] + tileY * meshParams.tileHeight};
            const float tileMax[3] = {boundsMin[0] + (tileX + 1) * meshParams.tileWidth, boundsMax[1],
                                      boundsMin[2] + (tileY + 1) * meshParams.tileHeight};
            unsigned char *navData = nullptr;
            int navDataSize = 0;
            QString tileError;
            if (!buildNavigationTile(input.vertices.constData(), vertexCount, input.triangles.constData(),
                                     triangleCount, input.triangleKinds.constData(), config, tileX, tileY, tileMin,
                                     tileMax, agentHeight, agentRadius, input.agentMaxClimb, input.obstacles,
                                     &navData, &navDataSize, &tileError)) {
                dtFree(navData);
                dtFreeNavMesh(navMesh);
                result.error = tileError;
                return result;
            }
            if (!navData)
                continue;

            if (dtStatusFailed(navMesh->addTile(navData, navDataSize, DT_TILE_FREE_DATA, 0, nullptr))) {
                dtFree(navData);
                dtFreeNavMesh(navMesh);
                result.error = QStringLiteral("Could not add a navigation tile");
                return result;
            }
            ++builtTiles;
        }
    }
    if (builtTiles == 0) {
        dtFreeNavMesh(navMesh);
        result.error = QStringLiteral("Navigation geometry produced no walkable polygons");
        return result;
    }

    result.mesh = navMesh;
    return result;
}

NavigationSystem::TileUpdate NavigationSystem::buildTiles(const BuildInput &input, const QList<AgentShape> &agents,
                                                          const QList<ObstacleArea> &areas)
{
    TileUpdate update;
    const int vertexCount = input.vertices.size() / 3;
    const int triangleCount = input.triangles.size() / 3;
    float boundsMin[3];
    float boundsMax[3];
    rcCalcBounds(input.vertices.constData(), vertexCount, boundsMin, boundsMax);

    for (int agent = 0; agent < agents.size(); ++agent) {
        rcConfig config;
        if (!makeConfig(input, agents.at(agent).height, agents.at(agent).radius, &config, &update.error))
            return update;

        int gridWidth = 0;
        int gridHeight = 0;
        rcCalcGridSize(boundsMin, boundsMax, config.cs, &gridWidth, &gridHeight);
        const int tileColumns = (gridWidth + config.tileSize - 1) / config.tileSize;
        const int tileRows = (gridHeight + config.tileSize - 1) / config.tileSize;
        const float tileWidth = float(config.tileSize) * config.cs;
        const float border = float(config.borderSize) * config.cs;

        QSet<QPair<int, int>> tiles;
        for (const auto &area : areas) {
            const int minX = qMax(0, qFloor((area.min[0] - border - boundsMin[0]) / tileWidth));
            const int maxX = qMin(tileColumns - 1, qFloor((area.max[0] + border - boundsMin[0]) / tileWidth));
            const int minY = qMax(0, qFloor((area.min[1] - border - boundsMin[2]) / tileWidth));
            const int maxY = qMin(tileRows - 1, qFloor((area.max[1] + border - boundsMin[2]) / tileWidth));
            for (int tileY = minY; tileY <= maxY; ++tileY) {
                for (int tileX = minX; tileX <= maxX; ++tileX)
                    tiles.insert({tileX, tileY});
            }
        }

        for (const auto &tile : std::as_const(tiles)) {
            const float tileMin[3] = {boundsMin[0] + tile.first * tileWidth, boundsMin[1],
                                      boundsMin[2] + tile.second * tileWidth};
            const float tileMax[3] = {boundsMin[0] + (tile.first + 1) * tileWidth, boundsMax[1],
                                      boundsMin[2] + (tile.second + 1) * tileWidth};
            TileBuild build;
            build.agent = agent;
            build.tileX = tile.first;
            build.tileY = tile.second;
            QString tileError;
            if (!buildNavigationTile(input.vertices.constData(), vertexCount, input.triangles.constData(),
                                     triangleCount, input.triangleKinds.constData(), config, tile.first,
                                     tile.second, tileMin, tileMax, agents.at(agent).height,
                                     agents.at(agent).radius, input.agentMaxClimb, input.obstacles, &build.data,
                                     &build.dataSize, &tileError)) {
                dtFree(build.data);
                update.error = tileError;
                continue;
            }
            update.tiles.append(build);
        }
    }
    return update;
}

NavigationSystem::ObstacleArea NavigationSystem::obstacleArea(const NavigationObstacleVolume &volume)
{
    float min[3];
    float max[3];
    volumeBounds(volume, min, max);
    ObstacleArea area;
    area.min[0] = min[0];
    area.min[1] = min[2];
    area.max[0] = max[0];
    area.max[1] = max[2];
    return area;
}

void NavigationSystem::startBuild(BuildInput input)
{
    for (const auto &job : std::as_const(m_buildJobs)) {
        const float agentHeight = job.height;
        const float agentRadius = job.radius;
        m_buildSynchronizer.addFuture(QtConcurrent::run([input, agentHeight, agentRadius] {
            return buildNavMesh(input, agentHeight, agentRadius);
        }));
    }

    auto futures = m_buildSynchronizer.futures();
    m_buildWatcher.setFuture(QtFuture::whenAll(futures.begin(), futures.end()));
}

QList<NavigationSystem::NavMeshBuild> NavigationSystem::takeBuildResults()
{
    QList<NavMeshBuild> results;
    const auto futures = m_buildSynchronizer.futures();
    results.reserve(futures.size());
    for (const auto &future : futures) {
        if (future.resultCount() > 0)
            results.append(future.result());
        else
            results.append(NavMeshBuild{});
    }
    m_buildSynchronizer.clearFutures();
    return results;
}

void NavigationSystem::updateNavMesh()
{
    if (m_shuttingDown || m_rebuildStarted)
        return;

    m_rebuildStarted = true;
    setStatus(Building);
    QTimer::singleShot(0, this, &NavigationSystem::rebuildNavMesh);
}

void NavigationSystem::rebuildNavMesh()
{
    m_rebuildStarted = false;
    if (m_shuttingDown)
        return;
    if (m_rebuildRunning) {
        m_rebuildNeeded = true;
        return;
    }

    QVector<float> vertices;
    QVector<int> triangles;
    QVector<quint32> triangleKinds;
    for (auto *node : std::as_const(m_nodes)) {
        auto *mesh = qobject_cast<NavigationMesh *>(node);
        if (!mesh)
            continue;

        QVector<float> meshVertices;
        QVector<int> meshTriangles;
        if (!mesh->copyTriangles(&meshVertices, &meshTriangles))
            continue;

        const int baseVertex = vertices.size() / 3;
        vertices += meshVertices;
        triangles.reserve(triangles.size() + meshTriangles.size());
        for (auto index : std::as_const(meshTriangles))
            triangles.append(index + baseVertex);
        const int meshTriangleCount = meshTriangles.size() / 3;
        const auto kind = surfaceKind(mesh->area(), mesh->flags());
        triangleKinds.reserve(triangleKinds.size() + meshTriangleCount);
        for (int i = 0; i < meshTriangleCount; ++i)
            triangleKinds.append(kind);
    }

    if (vertices.isEmpty() || triangles.isEmpty()) {
        freeCrowd();
        freeAgentMeshes(m_agentMeshes);
        ++m_meshGeneration;
        m_meshInput = {};
        m_appliedVolumes.clear();
        setStatus(Null);
        return;
    }

    if (m_cellSize <= 0.0f || m_cellHeight <= 0.0f) {
        qCWarning(lcQuick3dRecastNavigation) << "Navigation cell size and cell height must be positive";
        setStatus(Error);
        return;
    }
    if (m_tileSize < 1) {
        qCWarning(lcQuick3dRecastNavigation) << "Navigation tile size must be positive";
        setStatus(Error);
        return;
    }

    m_buildJobs.clear();
    if (m_agentSizes.isEmpty()) {
        AgentMesh job;
        job.radius = m_agentDiameter / 2;
        job.height = m_agentHeight;
        m_buildJobs.append(job);
    } else {
        for (auto *size : std::as_const(m_agentSizes)) {
            if (!size || !(size->diameter() > 0.0f) || !(size->height() > 0.0f))
                continue;
            AgentMesh job;
            job.size = size;
            job.radius = size->diameter() / 2;
            job.height = size->height();
            m_buildJobs.append(job);
        }
    }
    if (m_buildJobs.isEmpty()) {
        qCWarning(lcQuick3dRecastNavigation) << "NavigationAgentSize diameter and height must be positive";
        setStatus(Error);
        return;
    }

    BuildInput input;
    input.vertices = std::move(vertices);
    input.triangles = std::move(triangles);
    input.triangleKinds = std::move(triangleKinds);
    input.cellSize = m_cellSize;
    input.cellHeight = m_cellHeight;
    input.agentMaxClimb = m_agentMaxClimb;
    input.agentMaxSlope = m_agentMaxSlope;
    input.tileSize = m_tileSize;
    m_buildVolumes.clear();
    for (auto *node : std::as_const(m_obstacleNodes)) {
        auto *obstacle = static_cast<NavigationObstacle *>(node);
        if (!obstacle->m_complete || !obstacle->m_enabled)
            continue;
        const auto volume = obstacle->markedVolume();
        m_buildVolumes.insert(node, volume);
        input.obstacles.append(volume);
    }
    m_buildInput = input;
    m_buildInput.obstacles.clear();
    m_rebuildRunning = true;
    startBuild(std::move(input));
}

void NavigationSystem::finishRebuild()
{
    if (m_shuttingDown)
        return;

    const auto results = takeBuildResults();
    QString errorString;
    bool built = results.size() == m_buildJobs.size() && !m_buildJobs.isEmpty();
    if (built) {
        for (const auto &result : results) {
            if (result.error.isEmpty() && result.mesh)
                continue;
            errorString = result.error;
            built = false;
            break;
        }
    }
    if (!built) {
        if (!errorString.isEmpty())
            qWarning() << errorString;
        for (const auto &result : results)
            dtFreeNavMesh(result.mesh);
        freeAgentMeshes(m_buildJobs);
        m_rebuildRunning = false;
        if (m_rebuildNeeded) {
            m_rebuildNeeded = false;
            updateNavMesh();
            return;
        }
        setStatus(Error);
        return;
    }

    for (qsizetype i = 0; i < results.size(); ++i)
        m_buildJobs[i].mesh = results.at(i).mesh;

    freeCrowd();
    for (auto &slot : m_agentMeshes)
        dtFreeNavMesh(slot.mesh);
    m_agentMeshes = std::move(m_buildJobs);
    m_buildJobs.clear();
    m_rebuildRunning = false;
    ++m_meshGeneration;
    m_meshInput = std::move(m_buildInput);
    m_buildInput = {};
    m_appliedVolumes = m_buildVolumes;
    initCrowd();

    if (m_rebuildNeeded) {
        m_rebuildNeeded = false;
        updateNavMesh();
        return;
    }
    setStatus(Ready);
    updateObstacles();
}

void NavigationSystem::nodeChanged(QObject *object)
{
    if (m_obstacleNodes.contains(static_cast<NavigationNode *>(object)))
        updateObstacles();
    else
        updateNavMesh();
}

void NavigationSystem::updateObstacles()
{
    if (m_shuttingDown || m_tileUpdateStarted)
        return;

    m_tileUpdateStarted = true;
    QTimer::singleShot(0, this, &NavigationSystem::rebuildTiles);
}

void NavigationSystem::rebuildTiles()
{
    m_tileUpdateStarted = false;
    if (m_shuttingDown)
        return;
    if (m_rebuildStarted || m_rebuildRunning || m_agentMeshes.isEmpty())
        return;
    if (m_tileUpdateRunning) {
        m_tileUpdateNeeded = true;
        return;
    }

    QList<ObstacleArea> areas;
    QHash<NavigationNode *, NavigationObstacleVolume> volumes;
    for (auto *node : std::as_const(m_obstacleNodes)) {
        auto *obstacle = static_cast<NavigationObstacle *>(node);
        if (!obstacle->m_complete || !obstacle->m_enabled)
            continue;
        const auto volume = obstacle->markedVolume();
        volumes.insert(node, volume);
        const auto applied = m_appliedVolumes.constFind(node);
        if (applied == m_appliedVolumes.cend()) {
            areas.append(obstacleArea(volume));
        } else if (!(applied.value() == volume)) {
            areas.append(obstacleArea(applied.value()));
            areas.append(obstacleArea(volume));
        }
    }
    for (auto applied = m_appliedVolumes.cbegin(); applied != m_appliedVolumes.cend(); ++applied) {
        if (!volumes.contains(applied.key()))
            areas.append(obstacleArea(applied.value()));
    }
    if (areas.isEmpty())
        return;

    m_appliedVolumes = volumes;
    auto input = m_meshInput;
    input.obstacles = volumes.values();
    QList<AgentShape> agents;
    for (const auto &slot : std::as_const(m_agentMeshes))
        agents.append({slot.height, slot.radius});

    m_tileUpdateRunning = true;
    m_tileGeneration = m_meshGeneration;
    m_tileWatcher.setFuture(QtConcurrent::run([input, agents, areas] {
        return buildTiles(input, agents, areas);
    }));
}

void NavigationSystem::finishTileUpdate()
{
    if (m_shuttingDown)
        return;

    m_tileUpdateRunning = false;
    const auto update = m_tileWatcher.result();
    if (!update.error.isEmpty())
        qCWarning(lcQuick3dRecastNavigation) << update.error;

    const bool current = m_tileGeneration == m_meshGeneration;
    for (const auto &tile : update.tiles) {
        auto *mesh = current && tile.agent < m_agentMeshes.size() ? m_agentMeshes.at(tile.agent).mesh : nullptr;
        if (!mesh) {
            dtFree(tile.data);
            continue;
        }
        if (const dtTileRef ref = mesh->getTileRefAt(tile.tileX, tile.tileY, 0))
            mesh->removeTile(ref, nullptr, nullptr);
        if (tile.data && dtStatusFailed(mesh->addTile(tile.data, tile.dataSize, DT_TILE_FREE_DATA, 0, nullptr)))
            dtFree(tile.data);
    }

    if (m_tileUpdateNeeded) {
        m_tileUpdateNeeded = false;
        updateObstacles();
    }
}

void NavigationSystem::applyAgentFilter(const NavigationAgentSize *size)
{
    if (!size)
        return;

    for (auto &slot : m_agentMeshes) {
        if (slot.size != size || !slot.crowd)
            continue;
        if (dtQueryFilter *filter = slot.crowd->getEditableFilter(0))
            setFilter(filter, size->includeFlags(), size->excludeFlags(), size->areaCosts());
    }
}

int NavigationSystem::crowdFilterType(AgentMesh *slot, NavigationQueryFilter *filter)
{
    if (!slot || !slot->crowd || !filter)
        return 0;

    int index = -1;
    for (int i = 0; i < slot->filters.size() && index < 0; ++i) {
        if (slot->filters.at(i) == filter)
            index = i;
    }
    for (int i = 0; i < slot->filters.size() && index < 0; ++i) {
        if (!slot->filters.at(i))
            index = i;
    }
    if (index < 0) {
        if (slot->filters.size() >= DT_CROWD_MAX_QUERY_FILTER_TYPE - 1) {
            qCWarning(lcQuick3dRecastNavigation) << "Crowd has too many filters, the agent size's is used";
            return 0;
        }
        slot->filters.append(nullptr);
        index = int(slot->filters.size()) - 1;
    }
    slot->filters[index] = filter;
    if (dtQueryFilter *queryFilter = slot->crowd->getEditableFilter(index + 1))
        setFilter(queryFilter, filter->includeFlags(), filter->excludeFlags(), filter->areaCosts());
    return index + 1;
}

void NavigationSystem::initCrowd()
{
    freeCrowd();
    for (auto &slot : m_agentMeshes) {
        if (!slot.mesh || !(slot.radius > 0.0f))
            continue;

        slot.crowd = dtAllocCrowd();
        if (!slot.crowd || !slot.crowd->init(m_maxAgents, slot.radius, slot.mesh)) {
            qCWarning(lcQuick3dRecastNavigation) << "Failed to create the crowd";
            dtFreeCrowd(slot.crowd);
            slot.crowd = nullptr;
            continue;
        }

        slot.filters.clear();
        if (dtQueryFilter *filter = slot.crowd->getEditableFilter(0)) {
            if (slot.size)
                setFilter(filter, slot.size->includeFlags(), slot.size->excludeFlags(), slot.size->areaCosts());
            else
                setFilter(filter, 0x01, 0, {});
        }
    }

    for (auto *node : std::as_const(m_nodes)) {
        if (auto *agent = qobject_cast<CrowdAgent *>(node))
            agent->addToCrowd();
    }
}

void NavigationSystem::freeCrowd()
{
    for (auto *node : std::as_const(m_nodes)) {
        auto *agent = qobject_cast<CrowdAgent *>(node);
        if (!agent)
            continue;
        agent->m_index = -1;
        agent->m_crowd = nullptr;
    }
    for (auto &slot : m_agentMeshes) {
        dtFreeCrowd(slot.crowd);
        slot.crowd = nullptr;
        slot.filters.clear();
    }
}

void NavigationSystem::step(float dt)
{
    if (!(dt > 0.0f))
        return;

    bool stepping = false;
    for (const auto &slot : std::as_const(m_agentMeshes)) {
        if (!slot.crowd)
            continue;
        slot.crowd->update(dt, nullptr);
        stepping = true;
    }
    if (!stepping)
        return;

    for (auto *node : std::as_const(m_nodes)) {
        auto *agent = qobject_cast<CrowdAgent *>(node);
        if (!agent || !agent->m_crowd || agent->m_index < 0)
            continue;

        const auto *crowdAgent = agent->m_crowd->getAgent(agent->m_index);
        if (!crowdAgent || !crowdAgent->active)
            continue;

        const QVector3D scenePosition(crowdAgent->npos[0], crowdAgent->npos[1], crowdAgent->npos[2]);
        const auto *parentNode = static_cast<QQuick3DNode *>(agent->parentItem());
        const auto localPosition = parentNode ? parentNode->mapPositionFromScene(scenePosition)
                                              : scenePosition;
        agent->setPosition(localPosition);
    }
}

void NavigationSystem::qmlAppendAgentSize(QQmlListProperty<NavigationAgentSize> *list, NavigationAgentSize *size)
{
    if (!size)
        return;

    auto *self = static_cast<NavigationSystem *>(list->object);
    self->m_agentSizes.append(size);
    QObject::connect(size, &QObject::destroyed, self, [self, size] {
        self->m_agentSizes.removeAll(size);
    });
    QObject::connect(size, &NavigationAgentSize::includeFlagsChanged, self, [self, size] {
        self->applyAgentFilter(size);
    });
    QObject::connect(size, &NavigationAgentSize::excludeFlagsChanged, self, [self, size] {
        self->applyAgentFilter(size);
    });
    QObject::connect(size, &NavigationAgentSize::areaCostsChanged, self, [self, size] {
        self->applyAgentFilter(size);
    });
}

NavigationAgentSize *NavigationSystem::qmlAgentSizeAt(QQmlListProperty<NavigationAgentSize> *list, qsizetype index)
{
    auto *self = static_cast<NavigationSystem *>(list->object);
    return self->m_agentSizes.at(index);
}

qsizetype NavigationSystem::qmlAgentSizeCount(QQmlListProperty<NavigationAgentSize> *list)
{
    auto *self = static_cast<NavigationSystem *>(list->object);
    return self->m_agentSizes.count();
}

void NavigationSystem::qmlClearAgentSizes(QQmlListProperty<NavigationAgentSize> *list)
{
    auto *self = static_cast<NavigationSystem *>(list->object);
    for (auto *size : std::as_const(self->m_agentSizes)) {
        if (size)
            QObject::disconnect(size, nullptr, self, nullptr);
    }
    self->m_agentSizes.clear();
}

QT_END_NAMESPACE


