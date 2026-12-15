#ifndef NAVIGATIONOBSTACLE_P_H
#define NAVIGATIONOBSTACLE_P_H

#include <QtQuick3DRecastNavigation/qtquick3drecastnavigationglobal.h>
#include "navigationnode_p.h"

#include <QtCore/QSharedPointer>
#include <QtCore/QVector>

#include <cstring>

QT_BEGIN_NAMESPACE

struct NavigationObstacleVolume
{
    enum Shape { Cylinder, Box, OrientedBox, Mesh };
    Shape shape = Cylinder;
    float position[3] = {};
    float radius = 0.0f;
    float height = 0.0f;
    float halfExtents[3] = {};
    float polygon[12] = {};
    float minY = 0.0f;
    float maxY = 0.0f;
    QSharedPointer<const QVector<float>> triangles;
    float boundsMin[3] = {};
    float boundsMax[3] = {};
    int flags = 0;
    int area = -1;

    bool marks() const { return flags || area >= 0; }

    bool operator==(const NavigationObstacleVolume &other) const
    {
        return shape == other.shape && std::memcmp(position, other.position, sizeof(position)) == 0
                && radius == other.radius && height == other.height
                && std::memcmp(halfExtents, other.halfExtents, sizeof(halfExtents)) == 0
                && std::memcmp(polygon, other.polygon, sizeof(polygon)) == 0 && minY == other.minY
                && maxY == other.maxY && triangles == other.triangles
                && std::memcmp(boundsMin, other.boundsMin, sizeof(boundsMin)) == 0
                && std::memcmp(boundsMax, other.boundsMax, sizeof(boundsMax)) == 0 && flags == other.flags
                && area == other.area;
    }
};

class Q_QUICK3DRECASTNAVIGATION_EXPORT NavigationObstacle : public NavigationNode
{
    Q_OBJECT
    Q_PROPERTY(bool enabled READ isEnabled WRITE setEnabled NOTIFY enabledChanged)
    Q_PROPERTY(int flags READ flags WRITE setFlags NOTIFY flagsChanged)
    Q_PROPERTY(int area READ area WRITE setArea NOTIFY areaChanged)
    QML_NAMED_ELEMENT(NavigationObstacle)
    QML_UNCREATABLE("NavigationObstacle is an abstract base")

public:
    explicit NavigationObstacle(QQuick3DNode *parent = nullptr);
    ~NavigationObstacle() override;

    bool isEnabled() const;
    void setEnabled(bool enabled);

    int flags() const;
    void setFlags(int flags);

    int area() const;
    void setArea(int area);

signals:
    void enabledChanged();
    void flagsChanged();
    void areaChanged();

protected:
    void componentComplete() override;
    void updateObstacle();

private:
    friend class NavigationSystem;

    virtual NavigationObstacleVolume volume() const = 0;
    NavigationObstacleVolume markedVolume() const;

    bool m_complete = false;
    bool m_enabled = true;
    int m_flags = 0;
    int m_area = -1;
};

QT_END_NAMESPACE

#endif // NAVIGATIONOBSTACLE_P_H
