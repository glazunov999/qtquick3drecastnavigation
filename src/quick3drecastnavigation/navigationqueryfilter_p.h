#ifndef NAVIGATIONQUERYFILTER_P_H
#define NAVIGATIONQUERYFILTER_P_H

#include <QtQuick3DRecastNavigation/qtquick3drecastnavigationglobal.h>

#include <QtCore/QList>
#include <QtCore/QObject>
#include <QtQml/qqml.h>

QT_BEGIN_NAMESPACE

class Q_QUICK3DRECASTNAVIGATION_EXPORT NavigationQueryFilter : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int includeFlags READ includeFlags WRITE setIncludeFlags NOTIFY includeFlagsChanged)
    Q_PROPERTY(int excludeFlags READ excludeFlags WRITE setExcludeFlags NOTIFY excludeFlagsChanged)
    Q_PROPERTY(QList<qreal> areaCosts READ areaCosts WRITE setAreaCosts NOTIFY areaCostsChanged)
    QML_NAMED_ELEMENT(NavigationQueryFilter)

public:
    static constexpr int MaxAreas = 64;

    explicit NavigationQueryFilter(QObject *parent = nullptr);

    int includeFlags() const;
    void setIncludeFlags(int includeFlags);

    int excludeFlags() const;
    void setExcludeFlags(int excludeFlags);

    QList<qreal> areaCosts() const;
    void setAreaCosts(const QList<qreal> &areaCosts);

    static bool validFlags(int flags, const char *name);
    static bool validAreaCosts(const QList<qreal> &areaCosts);

signals:
    void includeFlagsChanged();
    void excludeFlagsChanged();
    void areaCostsChanged();

private:
    int m_includeFlags = 0x01;
    int m_excludeFlags = 0;
    QList<qreal> m_areaCosts;
};

QT_END_NAMESPACE

#endif // NAVIGATIONQUERYFILTER_P_H
