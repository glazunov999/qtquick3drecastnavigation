#include "navigationmeshobstacle_p.h"

#include "navigationmeshutils_p_p.h"

QT_BEGIN_NAMESPACE

NavigationMeshObstacle::NavigationMeshObstacle(QQuick3DNode *parent)
    : NavigationObstacle(parent)
{
    connect(this, &QQuick3DNode::sceneRotationChanged, this, &NavigationMeshObstacle::updateObstacle);
    connect(this, &QQuick3DNode::sceneScaleChanged, this, &NavigationMeshObstacle::updateObstacle);
}

QUrl NavigationMeshObstacle::source() const
{
    return m_source;
}

void NavigationMeshObstacle::setSource(const QUrl &source)
{
    if (m_source == source)
        return;

    m_source = source;
    m_triangles.reset();
    emit sourceChanged();
    updateObstacle();
}

NavigationObstacleVolume NavigationMeshObstacle::volume() const
{
    const auto transform = sceneTransform();
    if (!m_triangles || transform != m_transform) {
        m_transform = transform;
        QVector<float> vertices;
        QVector<int> indices;
        auto triangles = QSharedPointer<QVector<float>>::create();
        if (!m_source.isEmpty()
            && readNavigationMeshSource(m_source, const_cast<NavigationMeshObstacle *>(this), transform,
                                        &vertices, &indices)) {
            triangles->reserve(indices.size() * 3);
            for (const int index : std::as_const(indices)) {
                triangles->append(vertices.at(index * 3));
                triangles->append(vertices.at(index * 3 + 1));
                triangles->append(vertices.at(index * 3 + 2));
            }
        }
        for (int axis = 0; axis < 3; ++axis) {
            m_boundsMin[axis] = 0.0f;
            m_boundsMax[axis] = 0.0f;
        }
        for (qsizetype i = 0; i < triangles->size(); i += 3) {
            for (int axis = 0; axis < 3; ++axis) {
                const float value = triangles->at(i + axis);
                m_boundsMin[axis] = i ? qMin(m_boundsMin[axis], value) : value;
                m_boundsMax[axis] = i ? qMax(m_boundsMax[axis], value) : value;
            }
        }
        m_triangles = triangles;
    }

    NavigationObstacleVolume volume;
    volume.shape = NavigationObstacleVolume::Mesh;
    volume.triangles = m_triangles;
    for (int axis = 0; axis < 3; ++axis) {
        volume.boundsMin[axis] = m_boundsMin[axis];
        volume.boundsMax[axis] = m_boundsMax[axis];
    }
    return volume;
}

QT_END_NAMESPACE
