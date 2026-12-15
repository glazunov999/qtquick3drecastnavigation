#ifndef CROWDAGENT_P_H
#define CROWDAGENT_P_H

#include <QtQuick3DRecastNavigation/qtquick3drecastnavigationglobal.h>
#include "navigationagentsize_p.h"
#include "navigationnode_p.h"
#include "navigationqueryfilter_p.h"

#include <QtCore/QPointer>
#include <QtGui/QVector3D>

#include <DetourCrowd.h>

QT_BEGIN_NAMESPACE

class NavigationSystem;

class Q_QUICK3DRECASTNAVIGATION_EXPORT CrowdAgent : public NavigationNode
{
    Q_OBJECT
    Q_PROPERTY(float diameter READ diameter WRITE setDiameter NOTIFY diameterChanged)
    Q_PROPERTY(float height READ height WRITE setHeight NOTIFY heightChanged)
    Q_PROPERTY(NavigationAgentSize *agentSize READ agentSize WRITE setAgentSize NOTIFY agentSizeChanged)
    Q_PROPERTY(NavigationQueryFilter *filter READ filter WRITE setFilter NOTIFY filterChanged)
    Q_PROPERTY(float maxSpeed READ maxSpeed WRITE setMaxSpeed NOTIFY maxSpeedChanged)
    Q_PROPERTY(float maxAcceleration READ maxAcceleration WRITE setMaxAcceleration NOTIFY maxAccelerationChanged)
    Q_PROPERTY(float collisionQueryRange READ collisionQueryRange WRITE setCollisionQueryRange NOTIFY collisionQueryRangeChanged)
    Q_PROPERTY(float pathOptimizationRange READ pathOptimizationRange WRITE setPathOptimizationRange NOTIFY pathOptimizationRangeChanged)
    Q_PROPERTY(float separationWeight READ separationWeight WRITE setSeparationWeight NOTIFY separationWeightChanged)
    Q_PROPERTY(bool anticipateTurns READ anticipateTurns WRITE setAnticipateTurns NOTIFY anticipateTurnsChanged)
    Q_PROPERTY(bool obstacleAvoidance READ obstacleAvoidance WRITE setObstacleAvoidance NOTIFY obstacleAvoidanceChanged)
    Q_PROPERTY(int obstacleAvoidanceType READ obstacleAvoidanceType WRITE setObstacleAvoidanceType NOTIFY obstacleAvoidanceTypeChanged)
    Q_PROPERTY(bool optimizeVisibility READ optimizeVisibility WRITE setOptimizeVisibility NOTIFY optimizeVisibilityChanged)
    Q_PROPERTY(bool optimizeTopology READ optimizeTopology WRITE setOptimizeTopology NOTIFY optimizeTopologyChanged)
    Q_PROPERTY(bool separation READ separation WRITE setSeparation NOTIFY separationChanged)
    Q_PROPERTY(QVector3D target READ target WRITE setTarget NOTIFY targetChanged)
    QML_NAMED_ELEMENT(CrowdAgent)

public:
    explicit CrowdAgent(QQuick3DNode *parent = nullptr);
    ~CrowdAgent() override;

    float diameter() const;
    void setDiameter(float diameter);

    float height() const;
    void setHeight(float height);

    NavigationAgentSize *agentSize() const;
    void setAgentSize(NavigationAgentSize *agentSize);

    NavigationQueryFilter *filter() const;
    void setFilter(NavigationQueryFilter *filter);

    float maxSpeed() const;
    void setMaxSpeed(float maxSpeed);

    float maxAcceleration() const;
    void setMaxAcceleration(float maxAcceleration);

    float collisionQueryRange() const;
    void setCollisionQueryRange(float collisionQueryRange);

    float pathOptimizationRange() const;
    void setPathOptimizationRange(float pathOptimizationRange);

    float separationWeight() const;
    void setSeparationWeight(float separationWeight);

    bool anticipateTurns() const;
    void setAnticipateTurns(bool anticipateTurns);

    bool obstacleAvoidance() const;
    void setObstacleAvoidance(bool obstacleAvoidance);

    int obstacleAvoidanceType() const;
    void setObstacleAvoidanceType(int obstacleAvoidanceType);

    bool optimizeVisibility() const;
    void setOptimizeVisibility(bool optimizeVisibility);

    bool optimizeTopology() const;
    void setOptimizeTopology(bool optimizeTopology);

    bool separation() const;
    void setSeparation(bool separation);

    QVector3D target() const;
    void setTarget(const QVector3D &target);

signals:
    void diameterChanged();
    void heightChanged();
    void agentSizeChanged();
    void filterChanged();
    void maxSpeedChanged();
    void maxAccelerationChanged();
    void collisionQueryRangeChanged();
    void pathOptimizationRangeChanged();
    void separationWeightChanged();
    void anticipateTurnsChanged();
    void obstacleAvoidanceChanged();
    void obstacleAvoidanceTypeChanged();
    void optimizeVisibilityChanged();
    void optimizeTopologyChanged();
    void separationChanged();
    void targetChanged();

protected:
    void componentComplete() override;
    void init() override;
    void cleanup() override;

private:
    friend class NavigationSystem;

    void syncParameters();
    dtCrowdAgentParams parameters() const;
    void addToCrowd();
    void removeFromCrowd();
    void moveToTarget();
    void updateFilter();

    float m_diameter = 0.8f;
    float m_height = 1.8f;
    QPointer<NavigationAgentSize> m_agentSize;
    QPointer<NavigationQueryFilter> m_filter;
    int m_filterType = 0;
    float m_maxSpeed = 3.5f;
    float m_maxAcceleration = 8.0f;
    // DetourCrowd: radius * 8 and radius * 30
    float m_collisionQueryRange = 3.2f;
    float m_pathOptimizationRange = 12.0f;
    float m_separationWeight = 2.0f;
    bool m_anticipateTurns = true;
    bool m_obstacleAvoidance = true;
    int m_obstacleAvoidanceType = 0;
    bool m_optimizeVisibility = true;
    bool m_optimizeTopology = true;
    bool m_separation = false;
    QVector3D m_target;
    bool m_hasTarget = false;
    bool m_complete = false;
    QPointer<NavigationSystem> m_system;
    dtCrowd *m_crowd = nullptr;
    int m_index = -1;
};

QT_END_NAMESPACE

#endif // CROWDAGENT_P_H
