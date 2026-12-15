#include "navigationobstacle_p.h"

QT_BEGIN_NAMESPACE

NavigationObstacle::NavigationObstacle(QQuick3DNode *parent)
    : NavigationNode(parent, true)
{
    connect(this, &QQuick3DNode::scenePositionChanged, this, &NavigationObstacle::updateObstacle);
    connect(this, &QQuick3DNode::sceneRotationChanged, this, &NavigationObstacle::updateObstacle);
}

NavigationObstacle::~NavigationObstacle() = default;

void NavigationObstacle::componentComplete()
{
    m_complete = true;
    NavigationNode::componentComplete();
}

bool NavigationObstacle::isEnabled() const
{
    return m_enabled;
}

void NavigationObstacle::setEnabled(bool enabled)
{
    if (m_enabled == enabled)
        return;

    m_enabled = enabled;
    emit enabledChanged();
    updateObstacle();
}

int NavigationObstacle::flags() const
{
    return m_flags;
}

void NavigationObstacle::setFlags(int flags)
{
    if (m_flags == flags)
        return;

    if (flags < 0 || flags > 0xffff) {
        qWarning() << "Warning: 'flags' must fit in 16 bits, ignored";
        return;
    }

    m_flags = flags;
    emit flagsChanged();
    updateObstacle();
}

int NavigationObstacle::area() const
{
    return m_area;
}

void NavigationObstacle::setArea(int area)
{
    if (m_area == area)
        return;

    if (area < -1 || area > 63) {
        qWarning() << "Warning: 'area' must be -1 to 63, ignored";
        return;
    }

    m_area = area;
    emit areaChanged();
    updateObstacle();
}

NavigationObstacleVolume NavigationObstacle::markedVolume() const
{
    auto result = volume();
    result.flags = m_flags;
    result.area = m_area;
    return result;
}

void NavigationObstacle::updateObstacle()
{
    emit needsRebuild(this);
}

QT_END_NAMESPACE
