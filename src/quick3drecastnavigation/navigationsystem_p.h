#ifndef NAVIGATIONSYSTEM_P_H
#define NAVIGATIONSYSTEM_P_H

#include <QtQuick3DRecastNavigation/qtquick3drecastnavigationglobal.h>
#include "navigationagentsize_p.h"
#include "navigationobstacle_p.h"
#include "navigationqueryfilter_p.h"
#include "queryresult_p.h"

#include <QtCore/QFutureSynchronizer>
#include <QtCore/QFutureWatcher>
#include <QtCore/QHash>
#include <QtCore/QList>
#include <QtCore/QLoggingCategory>
#include <QtCore/QObject>
#include <QtCore/QPointer>
#include <QtCore/QSet>
#include <QtCore/QVariantMap>
#include <QtCore/QVector>
#include <QtGui/QVector3D>
#include <QtQml/QQmlListProperty>
#include <QtQml/qqml.h>

QT_BEGIN_NAMESPACE

Q_DECLARE_LOGGING_CATEGORY(lcQuick3dRecastNavigation)

class QQuick3DNode;
class CrowdAgent;
class NavigationAgentSize;
class NavigationNode;
class dtCrowd;
class dtNavMesh;
struct rcConfig;

class Q_QUICK3DRECASTNAVIGATION_EXPORT NavigationSystem : public QObject, public QQmlParserStatus
{
    Q_OBJECT
    Q_INTERFACES(QQmlParserStatus)
    Q_PROPERTY(QQuick3DNode *scene READ scene WRITE setScene NOTIFY sceneChanged)
    Q_PROPERTY(QQuick3DNode *viewport READ viewport WRITE setViewport NOTIFY viewportChanged)
    Q_PROPERTY(float cellSize READ cellSize WRITE setCellSize NOTIFY cellSizeChanged)
    Q_PROPERTY(float cellHeight READ cellHeight WRITE setCellHeight NOTIFY cellHeightChanged)
    Q_PROPERTY(int tileSize READ tileSize WRITE setTileSize NOTIFY tileSizeChanged)
    Q_PROPERTY(float agentHeight READ agentHeight WRITE setAgentHeight NOTIFY agentHeightChanged)
    Q_PROPERTY(float agentDiameter READ agentDiameter WRITE setAgentDiameter NOTIFY agentDiameterChanged)
    Q_PROPERTY(float agentMaxClimb READ agentMaxClimb WRITE setAgentMaxClimb NOTIFY agentMaxClimbChanged)
    Q_PROPERTY(float agentMaxSlope READ agentMaxSlope WRITE setAgentMaxSlope NOTIFY agentMaxSlopeChanged)
    Q_PROPERTY(int maxAgents READ maxAgents WRITE setMaxAgents NOTIFY maxAgentsChanged)
    Q_PROPERTY(QQmlListProperty<NavigationAgentSize> agentSizes READ agentSizes CONSTANT)
    Q_PROPERTY(Status status READ status NOTIFY statusChanged)
    QML_NAMED_ELEMENT(NavigationSystem)

public:
    enum Status { Null, Ready, Building, Error };
    Q_ENUM(Status)

    explicit NavigationSystem(QObject *parent = nullptr);
    ~NavigationSystem() override;

    void classBegin() override;
    void componentComplete() override;

    QQuick3DNode *scene() const;
    void setScene(QQuick3DNode *scene);

    QQuick3DNode *viewport() const;
    void setViewport(QQuick3DNode *viewport);

    Q_INVOKABLE void advanceCrowd(float dt);

    float cellSize() const;
    void setCellSize(float cellSize);

    float cellHeight() const;
    void setCellHeight(float cellHeight);

    int tileSize() const;
    void setTileSize(int tileSize);

    float agentHeight() const;
    void setAgentHeight(float agentHeight);

    float agentDiameter() const;
    void setAgentDiameter(float agentDiameter);

    float agentMaxClimb() const;
    void setAgentMaxClimb(float agentMaxClimb);

    float agentMaxSlope() const;
    void setAgentMaxSlope(float agentMaxSlope);

    int maxAgents() const;
    void setMaxAgents(int maxAgents);

    QQmlListProperty<NavigationAgentSize> agentSizes();

    Status status() const;

    static NavigationSystem *getSystem(QQuick3DNode *node);
    static void registerNode(NavigationNode *node);
    static void deregisterNode(NavigationNode *node);

    Q_INVOKABLE WallHitResult findDistanceToWall(NavigationAgentSize *agentSize, qulonglong startRef,
                                                 const QVector3D &center, float maxRadius,
                                                 NavigationQueryFilter *filter = nullptr) const;
    Q_INVOKABLE NeighbourhoodResult findLocalNeighbourhood(NavigationAgentSize *agentSize, qulonglong startRef,
                                                           const QVector3D &center, float radius,
                                                           int maxResult = 256,
                                                           NavigationQueryFilter *filter = nullptr) const;
    Q_INVOKABLE NearestPolyResult findNearestPoly(NavigationAgentSize *agentSize, const QVector3D &point,
                                                  const QVector3D &extents,
                                                  NavigationQueryFilter *filter = nullptr) const;
    Q_INVOKABLE PathResult findPath(NavigationAgentSize *agentSize, qulonglong startRef, qulonglong endRef,
                                    const QVector3D &startPos, const QVector3D &endPos,
                                    int maxPolys = 256, NavigationQueryFilter *filter = nullptr) const;
    Q_INVOKABLE AroundResult findPolysAroundCircle(NavigationAgentSize *agentSize, qulonglong startRef,
                                                   const QVector3D &center, float radius,
                                                   int maxResult = 256, NavigationQueryFilter *filter = nullptr) const;
    Q_INVOKABLE AroundResult findPolysAroundShape(NavigationAgentSize *agentSize, qulonglong startRef,
                                                  const QList<QVector3D> &vertices,
                                                  int maxResult = 256, NavigationQueryFilter *filter = nullptr) const;
    Q_INVOKABLE QVariantMap findRandomPoint(NavigationAgentSize *agentSize,
                                            NavigationQueryFilter *filter = nullptr) const;
    Q_INVOKABLE QVariantMap findRandomPointAroundCircle(NavigationAgentSize *agentSize, qulonglong startRef,
                                                        const QVector3D &center, float maxRadius,
                                                        NavigationQueryFilter *filter = nullptr) const;
    Q_INVOKABLE StraightPathResult findStraightPath(NavigationAgentSize *agentSize, const QVector3D &startPos,
                                                    const QVector3D &endPos,
                                                    const QList<qulonglong> &path) const;
    Q_INVOKABLE ClosestPointResult getClosestPointOnPoly(NavigationAgentSize *agentSize, qulonglong ref,
                                                         const QVector3D &pos) const;
    Q_INVOKABLE ClosestPointResult getClosestPointOnPolyBoundary(NavigationAgentSize *agentSize, qulonglong ref,
                                                                 const QVector3D &pos) const;
    Q_INVOKABLE QVariant getPolyHeight(NavigationAgentSize *agentSize, qulonglong ref,
                                       const QVector3D &pos) const;
    Q_INVOKABLE QVariant getPolyArea(NavigationAgentSize *agentSize, qulonglong ref) const;
    Q_INVOKABLE QVariant getPolyFlags(NavigationAgentSize *agentSize, qulonglong ref) const;
    Q_INVOKABLE QVariantMap moveAlongSurface(NavigationAgentSize *agentSize, qulonglong startRef,
                                             const QVector3D &startPos, const QVector3D &endPos,
                                             int maxVisited = 16, NavigationQueryFilter *filter = nullptr) const;
    Q_INVOKABLE RaycastResult raycast(NavigationAgentSize *agentSize, qulonglong startRef,
                                      const QVector3D &startPos, const QVector3D &endPos,
                                      int maxPath = 256, NavigationQueryFilter *filter = nullptr) const;

signals:
    void sceneChanged();
    void viewportChanged();
    void cellSizeChanged();
    void cellHeightChanged();
    void tileSizeChanged();
    void agentHeightChanged();
    void agentDiameterChanged();
    void agentMaxClimbChanged();
    void agentMaxSlopeChanged();
    void maxAgentsChanged();
    void statusChanged();

private:
    struct AgentMesh
    {
        QPointer<NavigationAgentSize> size;
        float radius = 0.0f;
        float height = 0.0f;
        dtNavMesh *mesh = nullptr;
        dtCrowd *crowd = nullptr;
        QList<QPointer<NavigationQueryFilter>> filters;
    };

    struct BuildInput
    {
        QVector<float> vertices;
        QVector<int> triangles;
        QVector<quint32> triangleKinds;
        float cellSize = 0.0f;
        float cellHeight = 0.0f;
        float agentMaxClimb = 0.0f;
        float agentMaxSlope = 0.0f;
        int tileSize = 0;
        QVector<NavigationObstacleVolume> obstacles;
    };

    struct NavMeshBuild
    {
        dtNavMesh *mesh = nullptr;
        QString error;
    };

    struct AgentShape
    {
        float height = 0.0f;
        float radius = 0.0f;
    };

    struct ObstacleArea
    {
        float min[2] = {};
        float max[2] = {};
    };

    struct TileBuild
    {
        int agent = 0;
        int tileX = 0;
        int tileY = 0;
        unsigned char *data = nullptr;
        int dataSize = 0;
    };

    struct TileUpdate
    {
        QList<TileBuild> tiles;
        QString error;
    };

    QQuick3DNode *nodeRoot() const;

    void matchOrphanNodes();
    void findNavigationNodes();

    void setStatus(Status status);

    const dtNavMesh *navMeshFor(const NavigationAgentSize *agentSize) const;
    AgentMesh *agentMeshFor(CrowdAgent *agent);
    void freeAgentMeshes(QList<AgentMesh> &meshes);
    static bool makeConfig(const BuildInput &input, float agentHeight, float agentRadius, rcConfig *config,
                           QString *error);
    static NavMeshBuild buildNavMesh(const BuildInput &input, float agentHeight, float agentRadius);
    static TileUpdate buildTiles(const BuildInput &input, const QList<AgentShape> &agents,
                                 const QList<ObstacleArea> &areas);
    static ObstacleArea obstacleArea(const NavigationObstacleVolume &volume);
    void startBuild(BuildInput input);
    QList<NavMeshBuild> takeBuildResults();

    void updateNavMesh();
    void rebuildNavMesh();
    void finishRebuild();
    void nodeChanged(QObject *object);
    void updateObstacles();
    void rebuildTiles();
    void finishTileUpdate();

    void applyAgentFilter(const NavigationAgentSize *size);
    static int crowdFilterType(AgentMesh *slot, NavigationQueryFilter *filter);
    void initCrowd();
    void freeCrowd();

    void step(float dt);

    static void qmlAppendAgentSize(QQmlListProperty<NavigationAgentSize> *list, NavigationAgentSize *size);
    static NavigationAgentSize *qmlAgentSizeAt(QQmlListProperty<NavigationAgentSize> *list, qsizetype index);
    static qsizetype qmlAgentSizeCount(QQmlListProperty<NavigationAgentSize> *list);
    static void qmlClearAgentSizes(QQmlListProperty<NavigationAgentSize> *list);

private:
    friend class CrowdAgent;

    float m_cellSize = 0.25f;
    float m_cellHeight = 0.1f;
    int m_tileSize = 32;
    float m_agentHeight = 1.8f;
    float m_agentDiameter = 0.8f;
    float m_agentMaxClimb = 0.4f;
    float m_agentMaxSlope = 45.0f;
    int m_maxAgents = 32;

    QPointer<QQuick3DNode> m_scene;
    QPointer<QQuick3DNode> m_viewport;
    QList<NavigationNode *> m_nodes;
    QList<NavigationAgentSize *> m_agentSizes;
    QList<AgentMesh> m_agentMeshes;
    QList<AgentMesh> m_buildJobs;
    QFutureWatcher<QList<QFuture<NavMeshBuild>>> m_buildWatcher;
    QFutureSynchronizer<NavMeshBuild> m_buildSynchronizer;

    BuildInput m_meshInput;
    BuildInput m_buildInput;
    QSet<NavigationNode *> m_obstacleNodes;
    QHash<NavigationNode *, NavigationObstacleVolume> m_appliedVolumes;
    QHash<NavigationNode *, NavigationObstacleVolume> m_buildVolumes;
    QFutureWatcher<TileUpdate> m_tileWatcher;

    int m_meshGeneration = 0;
    int m_tileGeneration = 0;
    bool m_tileUpdateStarted = false;
    bool m_tileUpdateRunning = false;
    bool m_tileUpdateNeeded = false;
    Status m_status = Null;
    bool m_rebuildStarted = false;
    bool m_rebuildRunning = false;
    bool m_rebuildNeeded = false;
    bool m_shuttingDown = false;
};

QT_END_NAMESPACE

#endif // NAVIGATIONSYSTEM_P_H
