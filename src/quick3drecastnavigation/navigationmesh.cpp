#include "navigationmesh_p.h"
#include "navigationmeshutils_p_p.h"

#include "navigationsystem_p.h"

#include <QtQuick3D/private/qquick3dmodel_p.h>
#include <QtQuick3DRuntimeRender/private/qssgrenderbuffermanager_p.h>
#include <QtQuick3DUtils/private/qssgmesh_p.h>

#include <QtGui/QMatrix4x4>
#include <QtGui/QVector3D>

#include <cstring>

QT_BEGIN_NAMESPACE

static bool attributeBySemantic(const QQuick3DGeometry *geometry,
                                QQuick3DGeometry::Attribute::Semantic semantic,
                                QQuick3DGeometry::Attribute *result)
{
    for (int i = 0; i < geometry->attributeCount(); ++i) {
        const auto attr = geometry->attribute(i);
        if (attr.semantic == semantic) {
            *result = attr;
            return true;
        }
    }
    return false;
}

static QVector3D positionAt(const char *vertexData, int stride, int offset, int index)
{
    QVector3D position;
    std::memcpy(&position, vertexData + stride * index + offset, sizeof(QVector3D));
    return position;
}

static bool appendTriangles(const char *vertexData, int vertexCount, int stride, int positionOffset,
                            const char *indexData, int indexCount, bool indexIsU16,
                            const QMatrix4x4 &transform, QVector<float> *vertices,
                            QVector<int> *triangles)
{
    if (vertexCount <= 0 || stride < positionOffset + int(sizeof(QVector3D)))
        return false;

    vertices->reserve(vertexCount * 3);
    for (int i = 0; i < vertexCount; ++i) {
        const auto position = transform.map(positionAt(vertexData, stride, positionOffset, i));
        vertices->append(position.x());
        vertices->append(position.y());
        vertices->append(position.z());
    }

    if (indexData && indexCount > 0) {
        if (indexCount % 3 != 0)
            return false;
        triangles->reserve(indexCount);
        for (int i = 0; i < indexCount; ++i) {
            const int index = indexIsU16
                    ? int(reinterpret_cast<const quint16 *>(indexData)[i])
                    : int(reinterpret_cast<const quint32 *>(indexData)[i]);
            if (index < 0 || index >= vertexCount)
                return false;
            triangles->append(index);
        }
        return true;
    }

    if (vertexCount % 3 != 0)
        return false;
    triangles->reserve(vertexCount);
    for (int i = 0; i < vertexCount; ++i)
        triangles->append(i);
    return true;
}

bool readNavigationMeshSource(const QUrl &source, QObject *context, const QMatrix4x4 &transform,
                              QVector<float> *vertices, QVector<int> *triangles)
{
    const auto meshPath = QQuick3DModel::translateMeshSource(source, context);
    const auto mesh = QSSGBufferManager::loadMeshData(QSSGRenderPath(meshPath));
    if (!mesh.isValid()) {
        qCWarning(lcQuick3dRecastNavigation) << "Could not read mesh from" << source;
        return false;
    }
    if (mesh.drawMode() != QSSGMesh::Mesh::DrawMode::Triangles) {
        qCWarning(lcQuick3dRecastNavigation) << "NavigationMesh source must use triangles" << source;
        return false;
    }

    const auto vertexBuffer = mesh.vertexBuffer();
    int positionOffset = -1;
    for (const auto &entry : vertexBuffer.entries) {
        if (entry.name == "attr_pos") {
            positionOffset = int(entry.offset);
            if (entry.componentType != QSSGMesh::Mesh::ComponentType::Float32
                || entry.componentCount != 3) {
                qCWarning(lcQuick3dRecastNavigation) << "NavigationMesh positions must be float3" << source;
                return false;
            }
            break;
        }
    }
    if (positionOffset < 0) {
        qCWarning(lcQuick3dRecastNavigation) << "NavigationMesh source has no position attribute" << source;
        return false;
    }

    const int stride = int(vertexBuffer.stride);
    if (stride <= 0 || vertexBuffer.data.size() % stride != 0) {
        qCWarning(lcQuick3dRecastNavigation) << "NavigationMesh source has an invalid stride" << source;
        return false;
    }

    const auto indexBuffer = mesh.indexBuffer();
    const char *indexData = nullptr;
    int indexCount = 0;
    bool indexIsU16 = false;
    if (!indexBuffer.data.isEmpty()) {
        if (indexBuffer.componentType == QSSGMesh::Mesh::ComponentType::UnsignedInt16) {
            indexIsU16 = true;
            if (indexBuffer.data.size() % int(sizeof(quint16)) != 0)
                return false;
            indexCount = indexBuffer.data.size() / int(sizeof(quint16));
        } else if (indexBuffer.componentType == QSSGMesh::Mesh::ComponentType::UnsignedInt32) {
            if (indexBuffer.data.size() % int(sizeof(quint32)) != 0)
                return false;
            indexCount = indexBuffer.data.size() / int(sizeof(quint32));
        } else {
            qCWarning(lcQuick3dRecastNavigation) << "NavigationMesh indices must be uint16 or uint32" << source;
            return false;
        }
        indexData = indexBuffer.data.constData();
    }

    if (!appendTriangles(vertexBuffer.data.constData(), vertexBuffer.data.size() / stride, stride,
                         positionOffset, indexData, indexCount, indexIsU16, transform, vertices,
                         triangles)) {
        vertices->clear();
        triangles->clear();
        qCWarning(lcQuick3dRecastNavigation) << "NavigationMesh source has invalid triangles" << source;
        return false;
    }
    return true;
}

NavigationMesh::NavigationMesh(QQuick3DNode *parent)
    : NavigationNode(parent, true)
{
}

NavigationMesh::~NavigationMesh() = default;

QUrl NavigationMesh::source() const
{
    return m_source;
}

void NavigationMesh::setSource(const QUrl &source)
{
    if (m_source == source)
        return;

    m_source = source;
    emit sourceChanged();
}

QQuick3DGeometry *NavigationMesh::geometry() const
{
    return m_geometry;
}

void NavigationMesh::setGeometry(QQuick3DGeometry *geometry)
{
    if (m_geometry == geometry)
        return;

    if (m_geometry)
        m_geometry->disconnect(this);

    m_geometry = geometry;

    if (m_geometry) {
        connect(m_geometry, &QQuick3DGeometry::geometryChanged, this, [this] {
            emit needsRebuild(this);
        });
        connect(m_geometry, &QObject::destroyed, this, &NavigationMesh::geometryDestroyed);
    }

    emit geometryChanged();
    emit needsRebuild(this);
}

int NavigationMesh::flags() const
{
    return m_flags;
}

void NavigationMesh::setFlags(int flags)
{
    if (m_flags == flags)
        return;

    if (flags < 0 || flags > 0xffff) {
        qWarning() << "Warning: 'flags' must fit in 16 bits, ignored";
        return;
    }

    m_flags = flags;
    emit flagsChanged();
    emit needsRebuild(this);
}

int NavigationMesh::area() const
{
    return m_area;
}

void NavigationMesh::setArea(int area)
{
    if (m_area == area)
        return;

    if (area < 0 || area > 63) {
        qWarning() << "Warning: 'area' must be 0 to 63, ignored";
        return;
    }

    m_area = area;
    emit areaChanged();
    emit needsRebuild(this);
}

void NavigationMesh::geometryDestroyed(QObject *geometry)
{
    if (geometry == m_geometry)
        setGeometry(nullptr);
}

bool NavigationMesh::copyTriangles(QVector<float> *vertices, QVector<int> *triangles) const
{
    if (!vertices || !triangles)
        return false;

    vertices->clear();
    triangles->clear();

    const auto transform = sceneTransform();

    if (m_geometry) {
        if (m_geometry->primitiveType() != QQuick3DGeometry::PrimitiveType::Triangles) {
            qCWarning(lcQuick3dRecastNavigation) << "NavigationMesh geometry must use triangles" << this;
            return false;
        }

        const auto vertexBuffer = m_geometry->vertexData();
        if (vertexBuffer.isEmpty()) {
            qCWarning(lcQuick3dRecastNavigation) << "NavigationMesh geometry has no vertex data" << this;
            return false;
        }

        QQuick3DGeometry::Attribute positionAttribute;
        if (!attributeBySemantic(m_geometry, QQuick3DGeometry::Attribute::PositionSemantic,
                                 &positionAttribute)) {
            qCWarning(lcQuick3dRecastNavigation) << "NavigationMesh geometry has no position attribute" << this;
            return false;
        }
        if (positionAttribute.componentType != QQuick3DGeometry::Attribute::F32Type) {
            qCWarning(lcQuick3dRecastNavigation) << "NavigationMesh positions must be float" << this;
            return false;
        }

        const int stride = m_geometry->stride();
        if (stride <= 0 || vertexBuffer.size() % stride != 0) {
            qCWarning(lcQuick3dRecastNavigation) << "NavigationMesh geometry has an invalid stride" << this;
            return false;
        }

        const auto indexBuffer = m_geometry->indexData();
        const char *indexData = nullptr;
        int indexCount = 0;
        bool indexIsU16 = false;
        if (!indexBuffer.isEmpty()) {
            QQuick3DGeometry::Attribute indexAttribute;
            if (!attributeBySemantic(m_geometry, QQuick3DGeometry::Attribute::IndexSemantic,
                                     &indexAttribute)) {
                qCWarning(lcQuick3dRecastNavigation)
                        << "NavigationMesh geometry has index data without an index attribute" << this;
                return false;
            }
            if (indexAttribute.componentType == QQuick3DGeometry::Attribute::U16Type) {
                indexIsU16 = true;
                if (indexBuffer.size() % int(sizeof(quint16)) != 0)
                    return false;
                indexCount = indexBuffer.size() / int(sizeof(quint16));
            } else if (indexAttribute.componentType == QQuick3DGeometry::Attribute::U32Type) {
                if (indexBuffer.size() % int(sizeof(quint32)) != 0)
                    return false;
                indexCount = indexBuffer.size() / int(sizeof(quint32));
            } else {
                qCWarning(lcQuick3dRecastNavigation) << "NavigationMesh indices must be uint16 or uint32" << this;
                return false;
            }
            indexData = indexBuffer.constData();
        }

        if (!appendTriangles(vertexBuffer.constData(), vertexBuffer.size() / stride,
                             stride, positionAttribute.offset, indexData, indexCount, indexIsU16,
                             transform, vertices, triangles)) {
            vertices->clear();
            triangles->clear();
            qCWarning(lcQuick3dRecastNavigation) << "NavigationMesh geometry has invalid triangles" << this;
            return false;
        }
        return true;
    }

    if (m_source.isEmpty())
        return false;

    return readNavigationMeshSource(m_source, const_cast<NavigationMesh *>(this), transform, vertices, triangles);
}

QT_END_NAMESPACE
