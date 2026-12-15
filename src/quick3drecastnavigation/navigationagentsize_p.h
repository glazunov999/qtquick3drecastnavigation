#ifndef NAVIGATIONAGENTSIZE_P_H
#define NAVIGATIONAGENTSIZE_P_H

#include <QtQuick3DRecastNavigation/qtquick3drecastnavigationglobal.h>

#include <QtCore/QList>
#include <QtCore/QObject>
#include <QtQml/qqml.h>

QT_BEGIN_NAMESPACE

class Q_QUICK3DRECASTNAVIGATION_EXPORT NavigationAgentSize : public QObject
{
    Q_OBJECT
    Q_PROPERTY(float diameter READ diameter WRITE setDiameter NOTIFY diameterChanged)
    Q_PROPERTY(float height READ height WRITE setHeight NOTIFY heightChanged)
    Q_PROPERTY(int includeFlags READ includeFlags WRITE setIncludeFlags NOTIFY includeFlagsChanged)
    Q_PROPERTY(int excludeFlags READ excludeFlags WRITE setExcludeFlags NOTIFY excludeFlagsChanged)
    Q_PROPERTY(QList<qreal> areaCosts READ areaCosts WRITE setAreaCosts NOTIFY areaCostsChanged)
    QML_NAMED_ELEMENT(NavigationAgentSize)

public:
    explicit NavigationAgentSize(QObject *parent = nullptr);

    float diameter() const;
    void setDiameter(float diameter);

    float height() const;
    void setHeight(float height);

    int includeFlags() const;
    void setIncludeFlags(int includeFlags);

    int excludeFlags() const;
    void setExcludeFlags(int excludeFlags);

    QList<qreal> areaCosts() const;
    void setAreaCosts(const QList<qreal> &areaCosts);

signals:
    void diameterChanged();
    void heightChanged();
    void includeFlagsChanged();
    void excludeFlagsChanged();
    void areaCostsChanged();

private:
    float m_diameter = 0.8f;
    float m_height = 1.8f;
    int m_includeFlags = 0x01;
    int m_excludeFlags = 0;
    QList<qreal> m_areaCosts;
};

QT_END_NAMESPACE

#endif // NAVIGATIONAGENTSIZE_P_H
