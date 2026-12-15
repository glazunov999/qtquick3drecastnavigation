set(PROJECT_NAME "test_auto_obstacle")

qt_internal_add_test(${PROJECT_NAME}
    GUI
    QMLTEST
    SOURCES
        ../shared/util.h
        tst_obstacle.cpp
    LIBRARIES
        Qt::Core
        Qt::Qml
        Qt::Gui
        Qt::Quick3D
    TESTDATA
        tst_obstacle.qml
    BUILTIN_TESTDATA
)

if(QT_BUILD_STANDALONE_TESTS)
    qt_import_qml_plugins(${PROJECT_NAME})
endif()

qt_add_qml_module(${PROJECT_NAME}
    URI TriangleGeometry
    VERSION 1.0
    QML_FILES
        tst_obstacle.qml
    SOURCES
        ../navigationmesh/examplegeometry.cpp
        ../navigationmesh/examplegeometry.h
    RESOURCE_PREFIX "/qt/qml"
    IMPORTS
        QtQuick3D
)

target_include_directories(${PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../navigationmesh)
