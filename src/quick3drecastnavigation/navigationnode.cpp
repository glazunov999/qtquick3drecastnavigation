#include "navigationnode_p.h"

#include "navigationsystem_p.h"

QT_BEGIN_NAMESPACE

NavigationNode::NavigationNode(QQuick3DNode *parent, bool needsNavMeshRebuild)
    : QQuick3DNode(parent)
    , m_needsNavMeshRebuild(needsNavMeshRebuild)
{
    NavigationSystem::registerNode(this);
}

NavigationNode::~NavigationNode()
{
    NavigationSystem::deregisterNode(this);
}

void NavigationNode::componentComplete()
{
    QQuick3DNode::componentComplete();
    NavigationSystem::registerNode(this);
}

void NavigationNode::itemChange(ItemChange change, const ItemChangeData &value)
{
    QQuick3DNode::itemChange(change, value);
    if (change == ItemParentHasChanged)
        NavigationSystem::registerNode(this);
}

void NavigationNode::init() {}

void NavigationNode::cleanup() {}

QT_END_NAMESPACE
