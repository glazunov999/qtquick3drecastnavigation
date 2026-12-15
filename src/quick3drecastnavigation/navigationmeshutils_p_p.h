#ifndef NAVIGATIONMESHUTILS_P_P_H
#define NAVIGATIONMESHUTILS_P_P_H

#include <QtQuick3DRecastNavigation/qtquick3drecastnavigationglobal.h>

#include <QtCore/QUrl>
#include <QtCore/QVector>
#include <QtGui/QMatrix4x4>

QT_BEGIN_NAMESPACE

bool readNavigationMeshSource(const QUrl &source, QObject *context, const QMatrix4x4 &transform,
                              QVector<float> *vertices, QVector<int> *triangles);

QT_END_NAMESPACE

#endif // NAVIGATIONMESHUTILS_P_P_H
