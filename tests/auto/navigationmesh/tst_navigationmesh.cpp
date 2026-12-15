#include <QtQuickTest/quicktest.h>
#include "../shared/util.h"

class tst_navigationmesh : public QObject
{
    Q_OBJECT
private slots:
    void skiptest() { QSKIP("This test will fail, skipping."); }
};

int main(int argc, char **argv)
{
    QString message = needSkip();
    if (!message.isEmpty()) {
        qWarning() << message;
        tst_navigationmesh skip;
        return QTest::qExec(&skip, argc, argv);
    }
    QTEST_SET_MAIN_SOURCE_PATH
    return quick_test_main(argc, argv, "tst_navigationmesh", QUICK_TEST_SOURCE_DIR);
}

#include "tst_navigationmesh.moc"
