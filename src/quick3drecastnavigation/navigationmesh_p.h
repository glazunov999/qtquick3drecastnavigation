#ifndef NAVIGATIONMESH_P_H
#define NAVIGATIONMESH_P_H

#include <QtQuick3DRecastNavigation/qtquick3drecastnavigationglobal.h>
#include "navigationnode_p.h"

#include <QtQuick3D/QQuick3DGeometry>
#include <QtCore/QUrl>
#include <QtCore/QVector>

QT_BEGIN_NAMESPACE

class Q_QUICK3DRECASTNAVIGATION_EXPORT NavigationMesh : public NavigationNode
{
    Q_OBJECT
    Q_PROPERTY(QUrl source READ source WRITE setSource NOTIFY sourceChanged)
    Q_PROPERTY(QQuick3DGeometry *geometry READ geometry WRITE setGeometry NOTIFY geometryChanged)
    Q_PROPERTY(int flags READ flags WRITE setFlags NOTIFY flagsChanged)
    Q_PROPERTY(int area READ area WRITE setArea NOTIFY areaChanged)
    QML_NAMED_ELEMENT(NavigationMesh)

public:
    explicit NavigationMesh(QQuick3DNode *parent = nullptr);
    ~NavigationMesh() override;

    QUrl source() const;
    void setSource(const QUrl &source);

    QQuick3DGeometry *geometry() const;
    void setGeometry(QQuick3DGeometry *geometry);

    int flags() const;
    void setFlags(int flags);

    int area() const;
    void setArea(int area);

signals:
    void sourceChanged();
    void geometryChanged();
    void flagsChanged();
    void areaChanged();

private:
    friend class NavigationSystem;

    bool copyTriangles(QVector<float> *vertices, QVector<int> *triangles) const;
    void geometryDestroyed(QObject *geometry);

    QUrl m_source;
    QQuick3DGeometry *m_geometry = nullptr;
    int m_flags = 0x01;
    int m_area = 0;
};

QT_END_NAMESPACE

#endif // NAVIGATIONMESH_P_H
