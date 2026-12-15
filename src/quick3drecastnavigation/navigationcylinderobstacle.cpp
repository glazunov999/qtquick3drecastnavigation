#include "navigationcylinderobstacle_p.h"

QT_BEGIN_NAMESPACE

NavigationCylinderObstacle::NavigationCylinderObstacle(QQuick3DNode *parent)
    : NavigationObstacle(parent)
{
}

float NavigationCylinderObstacle::diameter() const
{
    return m_diameter;
}

void NavigationCylinderObstacle::setDiameter(float diameter)
{
    if (qFuzzyCompare(m_diameter, diameter))
        return;

    if (!(diameter > 0.0f)) {
        qWarning() << "Warning: 'diameter' must be greater than zero, ignored";
        return;
    }

    m_diameter = diameter;
    emit diameterChanged();
    updateObstacle();
}

float NavigationCylinderObstacle::height() const
{
    return m_height;
}

void NavigationCylinderObstacle::setHeight(float height)
{
    if (qFuzzyCompare(m_height, height))
        return;

    if (!(height > 0.0f)) {
        qWarning() << "Warning: 'height' must be greater than zero, ignored";
        return;
    }

    m_height = height;
    emit heightChanged();
    updateObstacle();
}

NavigationObstacleVolume NavigationCylinderObstacle::volume() const
{
    NavigationObstacleVolume volume;
    const auto position = scenePosition();
    volume.shape = NavigationObstacleVolume::Cylinder;
    volume.position[0] = position.x();
    volume.position[1] = position.y();
    volume.position[2] = position.z();
    volume.radius = m_diameter / 2;
    volume.height = m_height;
    return volume;
}

QT_END_NAMESPACE
