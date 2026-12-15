#include "navigationboxobstacle_p.h"

QT_BEGIN_NAMESPACE

NavigationBoxObstacle::NavigationBoxObstacle(QQuick3DNode *parent)
    : NavigationObstacle(parent)
{
}

QVector3D NavigationBoxObstacle::extents() const
{
    return m_extents;
}

void NavigationBoxObstacle::setExtents(const QVector3D &extents)
{
    if (m_extents == extents)
        return;

    if (!(extents.x() > 0.0f) || !(extents.y() > 0.0f) || !(extents.z() > 0.0f)) {
        qWarning() << "Warning: 'extents' must be greater than zero, ignored";
        return;
    }

    m_extents = extents;
    emit extentsChanged();
    updateObstacle();
}

NavigationObstacleVolume NavigationBoxObstacle::volume() const
{
    NavigationObstacleVolume volume;
    const auto position = scenePosition();
    volume.shape = NavigationObstacleVolume::Box;
    volume.position[0] = position.x();
    volume.position[1] = position.y();
    volume.position[2] = position.z();
    volume.halfExtents[0] = m_extents.x() * 0.5f;
    volume.halfExtents[1] = m_extents.y() * 0.5f;
    volume.halfExtents[2] = m_extents.z() * 0.5f;
    return volume;
}

QT_END_NAMESPACE
