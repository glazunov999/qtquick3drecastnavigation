#include "crowdagent_p.h"

#include "navigationagentsize_p.h"
#include "navigationsystem_p.h"

#include <DetourNavMeshQuery.h>
#include <cstring>

QT_BEGIN_NAMESPACE

CrowdAgent::CrowdAgent(QQuick3DNode *parent)
    : NavigationNode(parent)
{
}

CrowdAgent::~CrowdAgent()
{
    CrowdAgent::cleanup();
}

void CrowdAgent::componentComplete()
{
    m_complete = true;
    NavigationNode::componentComplete();
}

void CrowdAgent::init()
{
    m_system = NavigationSystem::getSystem(this);
    addToCrowd();
}

void CrowdAgent::cleanup()
{
    removeFromCrowd();
    m_system = nullptr;
}

void CrowdAgent::syncParameters()
{
    if (!m_crowd || m_index < 0)
        return;

    const auto params = parameters();
    m_crowd->updateAgentParameters(m_index, &params);
}

dtCrowdAgentParams CrowdAgent::parameters() const
{
    dtCrowdAgentParams params;
    std::memset(&params, 0, sizeof(params));
    params.radius = m_diameter / 2;
    params.height = m_height;
    params.maxAcceleration = m_maxAcceleration;
    params.maxSpeed = m_maxSpeed;
    params.collisionQueryRange = m_collisionQueryRange;
    params.pathOptimizationRange = m_pathOptimizationRange;
    params.separationWeight = m_separationWeight;
    if (m_anticipateTurns)
        params.updateFlags |= DT_CROWD_ANTICIPATE_TURNS;
    if (m_obstacleAvoidance)
        params.updateFlags |= DT_CROWD_OBSTACLE_AVOIDANCE;
    if (m_optimizeVisibility)
        params.updateFlags |= DT_CROWD_OPTIMIZE_VIS;
    if (m_optimizeTopology)
        params.updateFlags |= DT_CROWD_OPTIMIZE_TOPO;
    if (m_separation)
        params.updateFlags |= DT_CROWD_SEPARATION;
    params.obstacleAvoidanceType = static_cast<unsigned char>(m_obstacleAvoidanceType);
    params.queryFilterType = static_cast<unsigned char>(m_filterType);
    return params;
}

void CrowdAgent::addToCrowd()
{
    if (!m_complete || !m_system)
        return;

    auto *slot = m_system->agentMeshFor(this);
    if (!slot || !slot->crowd || m_index >= 0)
        return;

    if (m_diameter / 2 > slot->radius)
        qCWarning(lcQuick3dRecastNavigation) << "CrowdAgent diameter is larger than the navigation mesh diameter";

    m_filterType = NavigationSystem::crowdFilterType(slot, m_filter);
    const auto scenePosition = this->scenePosition();
    const float position[3] = {scenePosition.x(), scenePosition.y(), scenePosition.z()};
    const auto params = parameters();
    m_crowd = slot->crowd;
    m_index = slot->crowd->addAgent(position, &params);
    if (m_index < 0) {
        m_crowd = nullptr;
        qCWarning(lcQuick3dRecastNavigation) << "Crowd is full";
        return;
    }
    moveToTarget();
}

void CrowdAgent::removeFromCrowd()
{
    if (m_index >= 0 && m_crowd)
        m_crowd->removeAgent(m_index);
    m_crowd = nullptr;
    m_index = -1;
    m_filterType = 0;
}

void CrowdAgent::moveToTarget()
{
    if (!m_crowd || m_index < 0 || !m_hasTarget)
        return;

    const auto *extents = m_crowd->getQueryHalfExtents();
    const auto *query = m_crowd->getNavMeshQuery();
    const auto *filter = m_crowd->getFilter(m_filterType);
    if (!extents || !query || !filter)
        return;

    const float position[3] = {m_target.x(), m_target.y(), m_target.z()};
    float nearest[3];
    dtPolyRef ref = 0;
    if (dtStatusFailed(query->findNearestPoly(position, extents, filter, &ref, nearest)) || !ref)
        return;

    m_crowd->requestMoveTarget(m_index, ref, nearest);
}

float CrowdAgent::diameter() const
{
    return m_diameter;
}

void CrowdAgent::setDiameter(float diameter)
{
    if (qFuzzyCompare(m_diameter, diameter))
        return;

    m_diameter = diameter;
    emit diameterChanged();
    syncParameters();
}

float CrowdAgent::height() const
{
    return m_height;
}

void CrowdAgent::setHeight(float height)
{
    if (qFuzzyCompare(m_height, height))
        return;

    m_height = height;
    emit heightChanged();
    syncParameters();
}

NavigationAgentSize *CrowdAgent::agentSize() const
{
    return m_agentSize;
}

void CrowdAgent::setAgentSize(NavigationAgentSize *agentSize)
{
    if (m_agentSize == agentSize)
        return;

    if (m_index >= 0) {
        qWarning() << "Warning: Changing 'agentSize' after the crowd is initialized will have no effect";
        return;
    }

    m_agentSize = agentSize;
    emit agentSizeChanged();
}

NavigationQueryFilter *CrowdAgent::filter() const
{
    return m_filter;
}

void CrowdAgent::setFilter(NavigationQueryFilter *filter)
{
    if (m_filter == filter)
        return;

    if (m_filter)
        m_filter->disconnect(this);

    m_filter = filter;

    if (m_filter) {
        connect(m_filter, &NavigationQueryFilter::includeFlagsChanged, this, &CrowdAgent::updateFilter);
        connect(m_filter, &NavigationQueryFilter::excludeFlagsChanged, this, &CrowdAgent::updateFilter);
        connect(m_filter, &NavigationQueryFilter::areaCostsChanged, this, &CrowdAgent::updateFilter);
        connect(m_filter, &QObject::destroyed, this, [this] {
            m_filter = nullptr;
            emit filterChanged();
            updateFilter();
        });
    }

    emit filterChanged();
    updateFilter();
}

void CrowdAgent::updateFilter()
{
    if (!m_crowd || m_index < 0 || !m_system)
        return;

    m_filterType = NavigationSystem::crowdFilterType(m_system->agentMeshFor(this), m_filter);
    syncParameters();
    moveToTarget();
}

float CrowdAgent::maxSpeed() const
{
    return m_maxSpeed;
}

void CrowdAgent::setMaxSpeed(float maxSpeed)
{
    if (qFuzzyCompare(m_maxSpeed, maxSpeed))
        return;

    m_maxSpeed = maxSpeed;
    emit maxSpeedChanged();
    syncParameters();
}

float CrowdAgent::maxAcceleration() const
{
    return m_maxAcceleration;
}

void CrowdAgent::setMaxAcceleration(float maxAcceleration)
{
    if (qFuzzyCompare(m_maxAcceleration, maxAcceleration))
        return;

    m_maxAcceleration = maxAcceleration;
    emit maxAccelerationChanged();
    syncParameters();
}

float CrowdAgent::collisionQueryRange() const
{
    return m_collisionQueryRange;
}

void CrowdAgent::setCollisionQueryRange(float collisionQueryRange)
{
    if (collisionQueryRange < 0.0f) {
        qWarning() << "Warning: 'collisionQueryRange' must not be negative, ignored";
        return;
    }
    if (qFuzzyCompare(m_collisionQueryRange, collisionQueryRange))
        return;

    m_collisionQueryRange = collisionQueryRange;
    emit collisionQueryRangeChanged();
    syncParameters();
}

float CrowdAgent::pathOptimizationRange() const
{
    return m_pathOptimizationRange;
}

void CrowdAgent::setPathOptimizationRange(float pathOptimizationRange)
{
    if (pathOptimizationRange < 0.0f) {
        qWarning() << "Warning: 'pathOptimizationRange' must not be negative, ignored";
        return;
    }
    if (qFuzzyCompare(m_pathOptimizationRange, pathOptimizationRange))
        return;

    m_pathOptimizationRange = pathOptimizationRange;
    emit pathOptimizationRangeChanged();
    syncParameters();
}

float CrowdAgent::separationWeight() const
{
    return m_separationWeight;
}

void CrowdAgent::setSeparationWeight(float separationWeight)
{
    if (separationWeight < 0.0f) {
        qWarning() << "Warning: 'separationWeight' must not be negative, ignored";
        return;
    }
    if (qFuzzyCompare(m_separationWeight, separationWeight))
        return;

    m_separationWeight = separationWeight;
    emit separationWeightChanged();
    syncParameters();
}

bool CrowdAgent::anticipateTurns() const
{
    return m_anticipateTurns;
}

void CrowdAgent::setAnticipateTurns(bool anticipateTurns)
{
    if (m_anticipateTurns == anticipateTurns)
        return;

    m_anticipateTurns = anticipateTurns;
    emit anticipateTurnsChanged();
    syncParameters();
}

bool CrowdAgent::obstacleAvoidance() const
{
    return m_obstacleAvoidance;
}

void CrowdAgent::setObstacleAvoidance(bool obstacleAvoidance)
{
    if (m_obstacleAvoidance == obstacleAvoidance)
        return;

    m_obstacleAvoidance = obstacleAvoidance;
    emit obstacleAvoidanceChanged();
    syncParameters();
}

int CrowdAgent::obstacleAvoidanceType() const
{
    return m_obstacleAvoidanceType;
}

void CrowdAgent::setObstacleAvoidanceType(int obstacleAvoidanceType)
{
    if (obstacleAvoidanceType < 0 || obstacleAvoidanceType >= DT_CROWD_MAX_OBSTAVOIDANCE_PARAMS) {
        qWarning() << "Warning: 'obstacleAvoidanceType' must be from 0 to"
                   << (DT_CROWD_MAX_OBSTAVOIDANCE_PARAMS - 1) << ", ignored";
        return;
    }
    if (m_obstacleAvoidanceType == obstacleAvoidanceType)
        return;

    m_obstacleAvoidanceType = obstacleAvoidanceType;
    emit obstacleAvoidanceTypeChanged();
    syncParameters();
}

bool CrowdAgent::optimizeVisibility() const
{
    return m_optimizeVisibility;
}

void CrowdAgent::setOptimizeVisibility(bool optimizeVisibility)
{
    if (m_optimizeVisibility == optimizeVisibility)
        return;

    m_optimizeVisibility = optimizeVisibility;
    emit optimizeVisibilityChanged();
    syncParameters();
}

bool CrowdAgent::optimizeTopology() const
{
    return m_optimizeTopology;
}

void CrowdAgent::setOptimizeTopology(bool optimizeTopology)
{
    if (m_optimizeTopology == optimizeTopology)
        return;

    m_optimizeTopology = optimizeTopology;
    emit optimizeTopologyChanged();
    syncParameters();
}

bool CrowdAgent::separation() const
{
    return m_separation;
}

void CrowdAgent::setSeparation(bool separation)
{
    if (m_separation == separation)
        return;

    m_separation = separation;
    emit separationChanged();
    syncParameters();
}

QVector3D CrowdAgent::target() const
{
    return m_target;
}

void CrowdAgent::setTarget(const QVector3D &target)
{
    if (m_hasTarget && m_target == target)
        return;

    m_target = target;
    m_hasTarget = true;
    emit targetChanged();
    moveToTarget();
}

QT_END_NAMESPACE
