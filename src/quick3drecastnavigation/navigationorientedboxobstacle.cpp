#include "navigationorientedboxobstacle_p.h"

#include <QtCore/QtMath>

QT_BEGIN_NAMESPACE

NavigationOrientedBoxObstacle::NavigationOrientedBoxObstacle(QQuick3DNode *parent)
    : NavigationObstacle(parent)
{
}

QVector3D NavigationOrientedBoxObstacle::extents() const
{
    return m_extents;
}

void NavigationOrientedBoxObstacle::setExtents(const QVector3D &extents)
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

NavigationObstacleVolume NavigationOrientedBoxObstacle::volume() const
{
    NavigationObstacleVolume volume;
    const auto half = m_extents * 0.5f;
    const QVector3D corners[4] = {
        mapPositionToScene(QVector3D(-half.x(), 0.0f, -half.z())),
        mapPositionToScene(QVector3D(half.x(), 0.0f, -half.z())),
        mapPositionToScene(QVector3D(half.x(), 0.0f, half.z())),
        mapPositionToScene(QVector3D(-half.x(), 0.0f, half.z()))
    };
    const auto bottom = mapPositionToScene(QVector3D(0.0f, -half.y(), 0.0f));
    const auto top = mapPositionToScene(QVector3D(0.0f, half.y(), 0.0f));

    volume.shape = NavigationObstacleVolume::OrientedBox;
    for (int i = 0; i < 4; ++i) {
        volume.polygon[i * 3] = corners[i].x();
        volume.polygon[i * 3 + 1] = corners[i].y();
        volume.polygon[i * 3 + 2] = corners[i].z();
    }
    volume.minY = qMin(bottom.y(), top.y());
    volume.maxY = qMax(bottom.y(), top.y());
    return volume;
}

QT_END_NAMESPACE
