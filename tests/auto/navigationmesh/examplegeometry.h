#ifndef EXAMPLEGEOMETRY_H
#define EXAMPLEGEOMETRY_H

#include <QtQuick3D/QQuick3DGeometry>

class ExampleTriangleGeometry : public QQuick3DGeometry
{
    Q_OBJECT
    QML_NAMED_ELEMENT(ExampleTriangleGeometry)
    Q_PROPERTY(float lift READ lift WRITE setLift NOTIFY liftChanged)

public:
    ExampleTriangleGeometry();

    float lift() const;
    void setLift(float lift);

signals:
    void liftChanged();

private:
    void rebuild();

    float m_lift = 0.0f;
};

#endif
