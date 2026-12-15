#####################################################################
## Quick3DRecastNavigation Module:
#####################################################################

qt_internal_add_qml_module(Quick3DRecastNavigation
    URI "QtQuick3D.RecastNavigation"
        VERSION "${PROJECT_VERSION}"
        CLASS_NAME QtQuick3DRecastNavigationPlugin
        PLUGIN_TARGET qquick3drecastnavigationplugin
        NO_PLUGIN_OPTIONAL
        NO_GENERATE_PLUGIN_SOURCE
    SOURCES
        crowdagent.cpp crowdagent_p.h
        navigationagentsize.cpp navigationagentsize_p.h
        navigationboxobstacle.cpp navigationboxobstacle_p.h
        navigationcylinderobstacle.cpp navigationcylinderobstacle_p.h
        navigationobstacle.cpp navigationobstacle_p.h
        navigationorientedboxobstacle.cpp navigationorientedboxobstacle_p.h
        navigationmeshobstacle.cpp navigationmeshobstacle_p.h
        queryresult.cpp queryresult_p.h
        navigationmesh.cpp navigationmesh_p.h
        navigationmeshutils_p_p.h
        navigationqueryfilter.cpp navigationqueryfilter_p.h
        navigationnode.cpp navigationnode_p.h
        navigationsystem.cpp navigationsystem_p.h
        qtquick3drecastnavigationglobal.h
        qtquick3drecastnavigationglobal_p.h
    SYSTEM_INCLUDE_DIRECTORIES
        ../3rdparty/recastnavigation/DebugUtils/Include
        ../3rdparty/recastnavigation/Detour/Include
        ../3rdparty/recastnavigation/DetourCrowd/Include
        ../3rdparty/recastnavigation/DetourTileCache/Include
        ../3rdparty/recastnavigation/Recast/Include
    LIBRARIES
        Qt::Concurrent
        Qt::CorePrivate
        Qt::GuiPrivate
        Qt::QmlPrivate
        Qt::Quick3DPrivate
        Qt::QuickPrivate
        Qt::BundledRecastNavigation
    PUBLIC_LIBRARIES
        Qt::Core
        Qt::Gui
        Qt::Qml
        Qt::Quick
        Qt::Quick3D
    PRIVATE_MODULE_INTERFACE
        Qt::CorePrivate
        Qt::GuiPrivate
        Qt::QmlPrivate
        Qt::Quick3D
        Qt::QuickPrivate
)

qt_internal_extend_target(qquick3drecastnavigationplugin
    SOURCES
        plugin.cpp
    LIBRARIES
        Qt::Quick3DRecastNavigationPrivate
)

# no qrc prefer: it breaks the Design Studio code model
get_target_property(_recast_qmldir_content Quick3DRecastNavigation _qt_internal_qmldir_content)
if(_recast_qmldir_content)
    string(REGEX REPLACE "\nprefer :[^\n]*\n" "\n" _recast_qmldir_content "${_recast_qmldir_content}")
    set_target_properties(Quick3DRecastNavigation PROPERTIES _qt_internal_qmldir_content "${_recast_qmldir_content}")
endif()
