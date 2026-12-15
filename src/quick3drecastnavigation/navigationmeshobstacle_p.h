#ifndef NAVIGATIONMESHOBSTACLE_P_H
#define NAVIGATIONMESHOBSTACLE_P_H

#include <QtQuick3DRecastNavigation/qtquick3drecastnavigationglobal.h>
#include "navigationobstacle_p.h"

#include <QtCore/QUrl>
#include <QtGui/QMatrix4x4>

QT_BEGIN_NAMESPACE

class Q_QUICK3DRECASTNAVIGATION_EXPORT NavigationMeshObstacle : public NavigationObstacle
{
    Q_OBJECT
    Q_PROPERTY(QUrl source READ source WRITE setSource NOTIFY sourceChanged)
    QML_NAMED_ELEMENT(NavigationMeshObstacle)

public:
    explicit NavigationMeshObstacle(QQuick3DNode *parent = nullptr);

    QUrl source() const;
    void setSource(const QUrl &source);

signals:
    void sourceChanged();

private:
    NavigationObstacleVolume volume() const override;

    QUrl m_source;
    mutable QSharedPointer<const QVector<float>> m_triangles;
    mutable QMatrix4x4 m_transform;
    mutable float m_boundsMin[3] = {};
    mutable float m_boundsMax[3] = {};
};

QT_END_NAMESPACE

#endif // NAVIGATIONMESHOBSTACLE_P_H
