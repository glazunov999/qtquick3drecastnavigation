#include "queryresult_p.h"

#include <utility>

QT_BEGIN_NAMESPACE

PathResult::PathResult(QList<qulonglong> refs, bool partial)
    : m_refs(std::move(refs))
    , m_partial(partial)
{
}

NearestPolyResult::NearestPolyResult(const QVector3D &position, qulonglong ref, bool overPoly)
    : m_position(position)
    , m_ref(ref)
    , m_overPoly(overPoly)
{
}

StraightPathResult::StraightPathResult(QList<QVector3D> points, QList<int> flags, QList<qulonglong> refs)
    : m_points(std::move(points))
    , m_flags(std::move(flags))
    , m_refs(std::move(refs))
{
}

ClosestPointResult::ClosestPointResult(const QVector3D &position, bool overPoly)
    : m_position(position)
    , m_overPoly(overPoly)
{
}

RaycastResult::RaycastResult(bool hit, float t, const QVector3D &position, const QVector3D &normal,
                             QList<qulonglong> refs)
    : m_hit(hit)
    , m_t(t)
    , m_position(position)
    , m_normal(normal)
    , m_refs(std::move(refs))
{
}

WallHitResult::WallHitResult(float distance, const QVector3D &position, const QVector3D &normal)
    : m_distance(distance)
    , m_position(position)
    , m_normal(normal)
{
}

NeighbourhoodResult::NeighbourhoodResult(QList<qulonglong> refs, QList<qulonglong> parents)
    : m_refs(std::move(refs))
    , m_parents(std::move(parents))
{
}

AroundResult::AroundResult(QList<qulonglong> refs, QList<qulonglong> parents, QList<float> costs)
    : m_refs(std::move(refs))
    , m_parents(std::move(parents))
    , m_costs(std::move(costs))
{
}

QT_END_NAMESPACE
