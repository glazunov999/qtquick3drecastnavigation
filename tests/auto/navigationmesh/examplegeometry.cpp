#include "examplegeometry.h"

#include <QtGui/QVector3D>

ExampleTriangleGeometry::ExampleTriangleGeometry()
{
    setStride(sizeof(QVector3D));
    setPrimitiveType(QQuick3DGeometry::PrimitiveType::Triangles);
    addAttribute(QQuick3DGeometry::Attribute::PositionSemantic, 0, QQuick3DGeometry::Attribute::F32Type);
    addAttribute(QQuick3DGeometry::Attribute::IndexSemantic, 0, QQuick3DGeometry::Attribute::U16Type);
    rebuild();
}

float ExampleTriangleGeometry::lift() const
{
    return m_lift;
}

void ExampleTriangleGeometry::setLift(float lift)
{
    if (qFuzzyCompare(m_lift, lift))
        return;

    m_lift = lift;
    rebuild();
    emit liftChanged();
}

void ExampleTriangleGeometry::rebuild()
{
    const QVector3D vertices[] = {
        QVector3D(0.0f, m_lift, 0.0f),
        QVector3D(10.0f, m_lift, 0.0f),
        QVector3D(10.0f, m_lift, 10.0f),
        QVector3D(0.0f, m_lift, 10.0f),
    };
    const quint16 indices[] = { 0, 2, 1, 0, 3, 2 };

    QByteArray vertexData(reinterpret_cast<const char *>(vertices), int(sizeof(vertices)));
    QByteArray indexData(reinterpret_cast<const char *>(indices), int(sizeof(indices)));
    setBounds(QVector3D(0.0f, m_lift, 0.0f), QVector3D(10.0f, m_lift, 10.0f));
    setVertexData(vertexData);
    setIndexData(indexData);
    update();
}
