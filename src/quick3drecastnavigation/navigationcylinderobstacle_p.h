#ifndef NAVIGATIONCYLINDEROBSTACLE_P_H
#define NAVIGATIONCYLINDEROBSTACLE_P_H

#include <QtQuick3DRecastNavigation/qtquick3drecastnavigationglobal.h>
#include "navigationobstacle_p.h"

QT_BEGIN_NAMESPACE

class Q_QUICK3DRECASTNAVIGATION_EXPORT NavigationCylinderObstacle : public NavigationObstacle
{
    Q_OBJECT
    Q_PROPERTY(float diameter READ diameter WRITE setDiameter NOTIFY diameterChanged)
    Q_PROPERTY(float height READ height WRITE setHeight NOTIFY heightChanged)
    QML_NAMED_ELEMENT(NavigationCylinderObstacle)

public:
    explicit NavigationCylinderObstacle(QQuick3DNode *parent = nullptr);

    float diameter() const;
    void setDiameter(float diameter);

    float height() const;
    void setHeight(float height);

signals:
    void diameterChanged();
    void heightChanged();

private:
    NavigationObstacleVolume volume() const override;

    float m_diameter = 1.0f;
    float m_height = 1.0f;
};

QT_END_NAMESPACE

#endif // NAVIGATIONCYLINDEROBSTACLE_P_H
