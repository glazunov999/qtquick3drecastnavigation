#ifndef NAVIGATIONORIENTEDBOXOBSTACLE_P_H
#define NAVIGATIONORIENTEDBOXOBSTACLE_P_H

#include <QtQuick3DRecastNavigation/qtquick3drecastnavigationglobal.h>
#include "navigationobstacle_p.h"

#include <QtGui/QVector3D>

QT_BEGIN_NAMESPACE

class Q_QUICK3DRECASTNAVIGATION_EXPORT NavigationOrientedBoxObstacle : public NavigationObstacle
{
    Q_OBJECT
    Q_PROPERTY(QVector3D extents READ extents WRITE setExtents NOTIFY extentsChanged)
    QML_NAMED_ELEMENT(NavigationOrientedBoxObstacle)

public:
    explicit NavigationOrientedBoxObstacle(QQuick3DNode *parent = nullptr);

    QVector3D extents() const;
    void setExtents(const QVector3D &extents);

signals:
    void extentsChanged();

private:
    NavigationObstacleVolume volume() const override;

    QVector3D m_extents = QVector3D(1.0f, 1.0f, 1.0f);
};

QT_END_NAMESPACE

#endif // NAVIGATIONORIENTEDBOXOBSTACLE_P_H
