#ifndef NAVIGATIONNODE_P_H
#define NAVIGATIONNODE_P_H

#include <QtQuick3DRecastNavigation/qtquick3drecastnavigationglobal.h>
#include <QtQuick3D/private/qquick3dnode_p.h>

QT_BEGIN_NAMESPACE

class Q_QUICK3DRECASTNAVIGATION_EXPORT NavigationNode : public QQuick3DNode
{
    Q_OBJECT
    QML_NAMED_ELEMENT(NavigationNode)
    QML_UNCREATABLE("NavigationNode is an abstract base")

public:
    explicit NavigationNode(QQuick3DNode *parent = nullptr, bool needsNavMeshRebuild = false);
    ~NavigationNode() override;

protected:
    void componentComplete() override;
    void itemChange(ItemChange change, const ItemChangeData &value) override;
    virtual void init();
    virtual void cleanup();
    inline bool needsNavMeshRebuild() const { return m_needsNavMeshRebuild; }

private:
    friend class NavigationSystem;

    bool m_needsNavMeshRebuild = false;

signals:
    void needsRebuild(QObject *object);
};

QT_END_NAMESPACE

#endif // NAVIGATIONNODE_P_H
