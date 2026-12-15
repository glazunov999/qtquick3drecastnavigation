#ifndef QUERYRESULT_P_H
#define QUERYRESULT_P_H

#include <QtQuick3DRecastNavigation/qtquick3drecastnavigationglobal.h>

#include <QtCore/QList>
#include <QtGui/QVector3D>
#include <QtQml/qqml.h>

QT_BEGIN_NAMESPACE

class Q_QUICK3DRECASTNAVIGATION_EXPORT PathResult
{
    Q_GADGET
    Q_PROPERTY(QList<qulonglong> refs READ refs CONSTANT)
    Q_PROPERTY(bool partial READ partial CONSTANT)
    QML_VALUE_TYPE(pathResult)

public:
    PathResult() = default;
    PathResult(QList<qulonglong> refs, bool partial);

    const QList<qulonglong> &refs() const { return m_refs; }
    bool partial() const { return m_partial; }

private:
    QList<qulonglong> m_refs;
    bool m_partial = false;
};

class Q_QUICK3DRECASTNAVIGATION_EXPORT NearestPolyResult
{
    Q_GADGET
    Q_PROPERTY(QVector3D position READ position CONSTANT)
    Q_PROPERTY(qulonglong ref READ ref CONSTANT)
    Q_PROPERTY(bool overPoly READ overPoly CONSTANT)
    QML_VALUE_TYPE(nearestPolyResult)

public:
    NearestPolyResult() = default;
    NearestPolyResult(const QVector3D &position, qulonglong ref, bool overPoly);

    QVector3D position() const { return m_position; }
    qulonglong ref() const { return m_ref; }
    bool overPoly() const { return m_overPoly; }

private:
    QVector3D m_position;
    qulonglong m_ref = 0;
    bool m_overPoly = false;
};

class Q_QUICK3DRECASTNAVIGATION_EXPORT StraightPathResult
{
    Q_GADGET
    Q_PROPERTY(QList<QVector3D> points READ points CONSTANT)
    Q_PROPERTY(QList<int> flags READ flags CONSTANT)
    Q_PROPERTY(QList<qulonglong> refs READ refs CONSTANT)
    QML_VALUE_TYPE(straightPathResult)

public:
    StraightPathResult() = default;
    StraightPathResult(QList<QVector3D> points, QList<int> flags, QList<qulonglong> refs);

    const QList<QVector3D> &points() const { return m_points; }
    const QList<int> &flags() const { return m_flags; }
    const QList<qulonglong> &refs() const { return m_refs; }

private:
    QList<QVector3D> m_points;
    QList<int> m_flags;
    QList<qulonglong> m_refs;
};

class Q_QUICK3DRECASTNAVIGATION_EXPORT RaycastResult
{
    Q_GADGET
    Q_PROPERTY(bool hit READ hit CONSTANT)
    Q_PROPERTY(float t READ t CONSTANT)
    Q_PROPERTY(QVector3D position READ position CONSTANT)
    Q_PROPERTY(QVector3D normal READ normal CONSTANT)
    Q_PROPERTY(QList<qulonglong> refs READ refs CONSTANT)
    QML_VALUE_TYPE(raycastResult)

public:
    RaycastResult() = default;
    RaycastResult(bool hit, float t, const QVector3D &position, const QVector3D &normal, QList<qulonglong> refs);

    bool hit() const { return m_hit; }
    float t() const { return m_t; }
    QVector3D position() const { return m_position; }
    QVector3D normal() const { return m_normal; }
    const QList<qulonglong> &refs() const { return m_refs; }

private:
    bool m_hit = false;
    float m_t = 1.0f;
    QVector3D m_position;
    QVector3D m_normal;
    QList<qulonglong> m_refs;
};

class Q_QUICK3DRECASTNAVIGATION_EXPORT WallHitResult
{
    Q_GADGET
    Q_PROPERTY(float distance READ distance CONSTANT)
    Q_PROPERTY(QVector3D position READ position CONSTANT)
    Q_PROPERTY(QVector3D normal READ normal CONSTANT)
    QML_VALUE_TYPE(wallHitResult)

public:
    WallHitResult() = default;
    WallHitResult(float distance, const QVector3D &position, const QVector3D &normal);

    float distance() const { return m_distance; }
    QVector3D position() const { return m_position; }
    QVector3D normal() const { return m_normal; }

private:
    float m_distance = 0.0f;
    QVector3D m_position;
    QVector3D m_normal;
};

class Q_QUICK3DRECASTNAVIGATION_EXPORT NeighbourhoodResult
{
    Q_GADGET
    Q_PROPERTY(QList<qulonglong> refs READ refs CONSTANT)
    Q_PROPERTY(QList<qulonglong> parents READ parents CONSTANT)
    QML_VALUE_TYPE(neighbourhoodResult)

public:
    NeighbourhoodResult() = default;
    NeighbourhoodResult(QList<qulonglong> refs, QList<qulonglong> parents);

    const QList<qulonglong> &refs() const { return m_refs; }
    const QList<qulonglong> &parents() const { return m_parents; }

private:
    QList<qulonglong> m_refs;
    QList<qulonglong> m_parents;
};

class Q_QUICK3DRECASTNAVIGATION_EXPORT AroundResult
{
    Q_GADGET
    Q_PROPERTY(QList<qulonglong> refs READ refs CONSTANT)
    Q_PROPERTY(QList<qulonglong> parents READ parents CONSTANT)
    Q_PROPERTY(QList<float> costs READ costs CONSTANT)
    QML_VALUE_TYPE(aroundResult)

public:
    AroundResult() = default;
    AroundResult(QList<qulonglong> refs, QList<qulonglong> parents, QList<float> costs);

    const QList<qulonglong> &refs() const { return m_refs; }
    const QList<qulonglong> &parents() const { return m_parents; }
    const QList<float> &costs() const { return m_costs; }

private:
    QList<qulonglong> m_refs;
    QList<qulonglong> m_parents;
    QList<float> m_costs;
};

class Q_QUICK3DRECASTNAVIGATION_EXPORT ClosestPointResult
{
    Q_GADGET
    Q_PROPERTY(QVector3D position READ position CONSTANT)
    Q_PROPERTY(bool overPoly READ overPoly CONSTANT)
    QML_VALUE_TYPE(closestPointResult)

public:
    ClosestPointResult() = default;
    ClosestPointResult(const QVector3D &position, bool overPoly);

    QVector3D position() const { return m_position; }
    bool overPoly() const { return m_overPoly; }

private:
    QVector3D m_position;
    bool m_overPoly = false;
};

QT_END_NAMESPACE

#endif // QUERYRESULT_P_H
