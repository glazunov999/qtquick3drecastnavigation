#include "navigationagentsize_p.h"

#include "navigationqueryfilter_p.h"

QT_BEGIN_NAMESPACE

NavigationAgentSize::NavigationAgentSize(QObject *parent)
    : QObject(parent)
{
}

float NavigationAgentSize::diameter() const
{
    return m_diameter;
}

void NavigationAgentSize::setDiameter(float diameter)
{
    if (qFuzzyCompare(m_diameter, diameter))
        return;

    if (!(diameter > 0.0f)) {
        qWarning() << "Warning: 'diameter' must be greater than zero, ignored";
        return;
    }

    m_diameter = diameter;
    emit diameterChanged();
}

float NavigationAgentSize::height() const
{
    return m_height;
}

void NavigationAgentSize::setHeight(float height)
{
    if (qFuzzyCompare(m_height, height))
        return;

    if (!(height > 0.0f)) {
        qWarning() << "Warning: 'height' must be greater than zero, ignored";
        return;
    }

    m_height = height;
    emit heightChanged();
}

int NavigationAgentSize::includeFlags() const
{
    return m_includeFlags;
}

void NavigationAgentSize::setIncludeFlags(int includeFlags)
{
    if (m_includeFlags == includeFlags)
        return;

    if (includeFlags < 0 || includeFlags > 0xffff) {
        qWarning() << "Warning: 'includeFlags' must fit in 16 bits, ignored";
        return;
    }

    m_includeFlags = includeFlags;
    emit includeFlagsChanged();
}

int NavigationAgentSize::excludeFlags() const
{
    return m_excludeFlags;
}

void NavigationAgentSize::setExcludeFlags(int excludeFlags)
{
    if (m_excludeFlags == excludeFlags)
        return;

    if (excludeFlags < 0 || excludeFlags > 0xffff) {
        qWarning() << "Warning: 'excludeFlags' must fit in 16 bits, ignored";
        return;
    }

    m_excludeFlags = excludeFlags;
    emit excludeFlagsChanged();
}

QList<qreal> NavigationAgentSize::areaCosts() const
{
    return m_areaCosts;
}

void NavigationAgentSize::setAreaCosts(const QList<qreal> &areaCosts)
{
    if (m_areaCosts == areaCosts || !NavigationQueryFilter::validAreaCosts(areaCosts))
        return;

    m_areaCosts = areaCosts;
    emit areaCostsChanged();
}

QT_END_NAMESPACE
