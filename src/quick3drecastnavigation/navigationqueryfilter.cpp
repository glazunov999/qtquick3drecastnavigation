#include "navigationqueryfilter_p.h"

#include <QtCore/QDebug>

QT_BEGIN_NAMESPACE

NavigationQueryFilter::NavigationQueryFilter(QObject *parent)
    : QObject(parent)
{
}

int NavigationQueryFilter::includeFlags() const
{
    return m_includeFlags;
}

void NavigationQueryFilter::setIncludeFlags(int includeFlags)
{
    if (m_includeFlags == includeFlags || !validFlags(includeFlags, "includeFlags"))
        return;

    m_includeFlags = includeFlags;
    emit includeFlagsChanged();
}

int NavigationQueryFilter::excludeFlags() const
{
    return m_excludeFlags;
}

void NavigationQueryFilter::setExcludeFlags(int excludeFlags)
{
    if (m_excludeFlags == excludeFlags || !validFlags(excludeFlags, "excludeFlags"))
        return;

    m_excludeFlags = excludeFlags;
    emit excludeFlagsChanged();
}

QList<qreal> NavigationQueryFilter::areaCosts() const
{
    return m_areaCosts;
}

void NavigationQueryFilter::setAreaCosts(const QList<qreal> &areaCosts)
{
    if (m_areaCosts == areaCosts || !validAreaCosts(areaCosts))
        return;

    m_areaCosts = areaCosts;
    emit areaCostsChanged();
}

bool NavigationQueryFilter::validFlags(int flags, const char *name)
{
    if (flags >= 0 && flags <= 0xffff)
        return true;
    qWarning().nospace() << "Warning: '" << name << "' must fit in 16 bits, ignored";
    return false;
}

bool NavigationQueryFilter::validAreaCosts(const QList<qreal> &areaCosts)
{
    if (areaCosts.size() > MaxAreas) {
        qWarning() << "Warning: 'areaCosts' must have no more than" << MaxAreas << "costs, ignored";
        return false;
    }
    for (const qreal cost : areaCosts) {
        if (!(cost >= 1.0)) {
            qWarning() << "Warning: 'areaCosts' must be 1 or more, ignored";
            return false;
        }
    }
    return true;
}

QT_END_NAMESPACE
