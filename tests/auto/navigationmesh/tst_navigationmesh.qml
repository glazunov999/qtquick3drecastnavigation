import QtQuick
import QtQuick3D
import QtQuick3D.RecastNavigation
import QtTest
import TriangleGeometry

Item {
    width: 640
    height: 480
    visible: true

    NavigationSystem {
        id: navigation
        scene: scene
    }

    NavigationAgentSize {
        id: smallSize
        diameter: 0.4
        height: 1
    }

    NavigationAgentSize {
        id: largeSize
        diameter: 1.6
        height: 2
    }

    NavigationQueryFilter {
        id: queryFilter
    }

    View3D {
        anchors.fill: parent

        environment: SceneEnvironment {
            clearColor: "#d6dbdf"
            backgroundMode: SceneEnvironment.Color
        }

        PerspectiveCamera {
            position: Qt.vector3d(0, 8, 16)
            eulerRotation: Qt.vector3d(-25, 0, 0)
        }

        Node {
            id: scene

            ExampleTriangleGeometry {
                id: ground
            }

            Model {
                geometry: ground
            }

            NavigationMesh {
                id: navMesh
            }
        }
    }

    SignalSpy {
        id: sourceSpy
        target: navMesh
        signalName: "sourceChanged"
    }

    SignalSpy {
        id: geometrySpy
        target: navMesh
        signalName: "geometryChanged"
    }

    SignalSpy {
        id: rebuildSpy
        target: navMesh
        signalName: "needsRebuild"
    }

    SignalSpy {
        id: filterSpy
        target: queryFilter
        signalName: "areaCostsChanged"
    }

    SignalSpy {
        id: costsSpy
        target: smallSize
        signalName: "areaCostsChanged"
    }

    TestCase {
        name: "NavigationMesh"
        when: windowShown

        function test_source() {
            compare(navMesh.source, "")
            sourceSpy.clear()
            rebuildSpy.clear()

            navMesh.source = "qrc:/meshes/ground.mesh"
            compare(navMesh.source, "qrc:/meshes/ground.mesh")
            compare(sourceSpy.count, 1)
            compare(rebuildSpy.count, 0)

            navMesh.source = "qrc:/meshes/ground.mesh"
            compare(sourceSpy.count, 1)

            navMesh.source = ""
            compare(navMesh.source, "")
            compare(sourceSpy.count, 2)
            compare(rebuildSpy.count, 0)
        }

        function test_agentSizes() {
            compare(navigation.agentSizes.length, 0)
            compare(navigation.status, NavigationSystem.Null)

            navigation.agentSizes = [smallSize, largeSize]
            compare(navigation.agentSizes.length, 2)
            navMesh.geometry = ground
            compare(navigation.status, NavigationSystem.Building)
            tryVerify(function() { return navigation.status === NavigationSystem.Ready })

            const start = Qt.vector3d(2, 0, 2)
            const extents = Qt.vector3d(4, 8, 4)
            verify(navigation.findNearestPoly(smallSize, start, extents).ref)
            verify(navigation.findNearestPoly(largeSize, start, extents).ref)

            navMesh.geometry = null
            navigation.agentSizes = []
            wait(50)
            compare(navigation.agentSizes.length, 0)
            compare(navigation.status, NavigationSystem.Null)
        }

        function test_findPath() {
            const start = Qt.vector3d(2, 0, 2)
            const end = Qt.vector3d(8, 0, 8)
            const pickExtents = Qt.vector3d(4, 8, 4)
            verify(!navigation.findNearestPoly(smallSize, start, pickExtents).ref)
            const missing = navigation.findPath(smallSize, 0, 0, start, end)
            compare(missing.refs.length, 0)
            compare(missing.partial, false)
            compare(navigation.findStraightPath(smallSize, start, end, []).points.length, 0)
            compare(navigation.status, NavigationSystem.Null)

            navigation.agentSizes = [smallSize]
            navMesh.geometry = ground
            compare(navigation.status, NavigationSystem.Building)
            let nearestStart = ({})
            tryVerify(function() {
                nearestStart = navigation.findNearestPoly(smallSize, start, pickExtents)
                return nearestStart.ref
            })
            compare(navigation.status, NavigationSystem.Ready)
            const nearestEnd = navigation.findNearestPoly(smallSize, end, pickExtents)
            verify(nearestEnd.ref)
            verify(nearestStart.overPoly)
            verify(nearestEnd.overPoly)
            fuzzyCompare(nearestStart.position.x, start.x, 1)
            fuzzyCompare(nearestStart.position.z, start.z, 1)

            const corridor = navigation.findPath(smallSize, nearestStart.ref, nearestEnd.ref,
                                                  nearestStart.position, nearestEnd.position)
            verify(corridor.refs.length >= 1)
            compare(corridor.partial, corridor.refs[corridor.refs.length - 1] !== nearestEnd.ref)
            let endPos = nearestEnd.position
            if (corridor.partial) {
                const clamped = navigation.getClosestPointOnPoly(smallSize, corridor.refs[corridor.refs.length - 1], nearestEnd.position)
                endPos = clamped.position
            }

            const path = navigation.findStraightPath(smallSize, nearestStart.position, endPos, corridor.refs)
            verify(path.points.length >= 2)
            compare(path.flags.length, path.points.length)
            compare(path.refs.length, path.points.length)
            verify(path.flags[0] & 1)
            verify(path.flags[path.flags.length - 1] & 2)
            fuzzyCompare(path.points[0].x, start.x, 1)
            fuzzyCompare(path.points[0].z, start.z, 1)
            fuzzyCompare(path.points[path.points.length - 1].x, end.x, 1)
            fuzzyCompare(path.points[path.points.length - 1].z, end.z, 1)
            for (let i = 0; i < path.points.length; ++i) {
                verify(path.points[i].x >= -1 && path.points[i].x <= 11)
                verify(path.points[i].z >= -1 && path.points[i].z <= 11)
            }

            verify(!navigation.findNearestPoly(smallSize, Qt.vector3d(100, 0, 100), pickExtents).ref)

            navMesh.geometry = null
            navigation.agentSizes = []
            compare(navigation.status, NavigationSystem.Building)
            wait(50)
            compare(navigation.status, NavigationSystem.Null)
        }

        function test_flags() {
            compare(navMesh.flags, 0x01)
            compare(smallSize.includeFlags, 0x01)
            compare(smallSize.excludeFlags, 0)
            rebuildSpy.clear()

            navMesh.flags = 0x06
            compare(navMesh.flags, 0x06)
            compare(rebuildSpy.count, 1)
            navMesh.flags = 0x06
            compare(rebuildSpy.count, 1)

            ignoreWarning(new RegExp("Warning: 'flags' must fit in 16 bits, ignored"))
            navMesh.flags = 0x10000
            compare(navMesh.flags, 0x06)

            navMesh.flags = 0x02
            smallSize.includeFlags = 0x02
            navigation.agentSizes = [smallSize]
            navMesh.geometry = ground
            const start = Qt.vector3d(2, 0, 2)
            const extents = Qt.vector3d(4, 8, 4)
            let nearest = ({})
            tryVerify(function() {
                nearest = navigation.findNearestPoly(smallSize, start, extents)
                return nearest.ref
            })

            smallSize.includeFlags = 0x01
            verify(!navigation.findNearestPoly(smallSize, start, extents).ref)

            smallSize.includeFlags = 0x03
            smallSize.excludeFlags = 0x02
            verify(!navigation.findNearestPoly(smallSize, start, extents).ref)

            smallSize.includeFlags = 0x01
            smallSize.excludeFlags = 0
            navMesh.flags = 0x01
            navMesh.geometry = null
            navigation.agentSizes = []
            wait(50)
            compare(navigation.status, NavigationSystem.Null)
        }

        function test_geometry() {
            compare(navMesh.geometry, null)
            geometrySpy.clear()
            rebuildSpy.clear()

            navMesh.geometry = ground
            compare(navMesh.geometry, ground)
            compare(geometrySpy.count, 1)
            compare(rebuildSpy.count, 1)

            navMesh.geometry = ground
            compare(geometrySpy.count, 1)
            compare(rebuildSpy.count, 1)

            navMesh.geometry = null
            compare(navMesh.geometry, null)
            compare(geometrySpy.count, 2)
            compare(rebuildSpy.count, 2)
            wait(50)
        }

        function test_geometryUpdate() {
            navMesh.geometry = ground
            rebuildSpy.clear()

            ground.lift = 1
            tryCompare(rebuildSpy, "count", 1)
            wait(50)

            navMesh.geometry = null
            ground.lift = 0
        }

        function test_readd() {
            for (let i = 0; i < 5; ++i) {
                navMesh.geometry = ground
                compare(navMesh.geometry, ground)
                navMesh.geometry = null
                compare(navMesh.geometry, null)
            }
            wait(50)
        }

        function test_area() {
            compare(navMesh.area, 0)
            rebuildSpy.clear()

            navMesh.area = 7
            compare(navMesh.area, 7)
            compare(rebuildSpy.count, 1)
            navMesh.area = 7
            compare(rebuildSpy.count, 1)

            ignoreWarning("Warning: 'area' must be 0 to 63, ignored")
            navMesh.area = 64
            compare(navMesh.area, 7)
            ignoreWarning("Warning: 'area' must be 0 to 63, ignored")
            navMesh.area = -1
            compare(navMesh.area, 7)

            navMesh.flags = 0x05
            navigation.agentSizes = [smallSize]
            navMesh.geometry = ground
            const start = Qt.vector3d(2, 0, 2)
            const extents = Qt.vector3d(4, 8, 4)
            let nearest = ({})
            tryVerify(function() {
                nearest = navigation.findNearestPoly(smallSize, start, extents)
                return nearest.ref
            })
            compare(navigation.getPolyArea(smallSize, nearest.ref), 7)
            compare(navigation.getPolyFlags(smallSize, nearest.ref), 0x05)
            compare(navigation.getPolyArea(smallSize, 0), undefined)
            compare(navigation.getPolyFlags(smallSize, 0), undefined)
            compare(navigation.getPolyArea(largeSize, nearest.ref), undefined)

            navMesh.area = 0
            navMesh.flags = 0x01
            navMesh.geometry = null
            navigation.agentSizes = []
            wait(50)
            compare(navigation.status, NavigationSystem.Null)
        }

        function test_queryFilterProperties() {
            compare(queryFilter.includeFlags, 0x01)
            compare(queryFilter.excludeFlags, 0)
            compare(queryFilter.areaCosts.length, 0)
            filterSpy.clear()

            queryFilter.includeFlags = 0x03
            queryFilter.excludeFlags = 0x02
            queryFilter.areaCosts = [1, 2.5]
            compare(queryFilter.includeFlags, 0x03)
            compare(queryFilter.excludeFlags, 0x02)
            compare(queryFilter.areaCosts.length, 2)
            compare(queryFilter.areaCosts[1], 2.5)
            compare(filterSpy.count, 1)
            queryFilter.areaCosts = [1, 2.5]
            compare(filterSpy.count, 1)

            ignoreWarning("Warning: 'includeFlags' must fit in 16 bits, ignored")
            queryFilter.includeFlags = 0x10000
            compare(queryFilter.includeFlags, 0x03)
            ignoreWarning("Warning: 'excludeFlags' must fit in 16 bits, ignored")
            queryFilter.excludeFlags = -1
            compare(queryFilter.excludeFlags, 0x02)
            ignoreWarning("Warning: 'areaCosts' must be 1 or more, ignored")
            queryFilter.areaCosts = [1, 0.5]
            compare(queryFilter.areaCosts[1], 2.5)
            const tooMany = []
            for (let i = 0; i < 65; ++i)
                tooMany.push(1)
            ignoreWarning(new RegExp("Warning: 'areaCosts' must have no more than 64 costs, ignored"))
            queryFilter.areaCosts = tooMany
            compare(queryFilter.areaCosts.length, 2)

            queryFilter.includeFlags = 0x01
            queryFilter.excludeFlags = 0
            queryFilter.areaCosts = []
        }

        function test_agentSizeAreaCosts() {
            compare(smallSize.areaCosts.length, 0)
            costsSpy.clear()

            smallSize.areaCosts = [1, 3]
            compare(smallSize.areaCosts.length, 2)
            compare(costsSpy.count, 1)
            smallSize.areaCosts = [1, 3]
            compare(costsSpy.count, 1)

            ignoreWarning("Warning: 'areaCosts' must be 1 or more, ignored")
            smallSize.areaCosts = [0]
            compare(smallSize.areaCosts.length, 2)

            smallSize.areaCosts = []
        }

        function test_queryFilter() {
            navMesh.flags = 0x02
            navigation.agentSizes = [smallSize]
            navMesh.geometry = ground
            const start = Qt.vector3d(2, 0, 2)
            const end = Qt.vector3d(8, 0, 8)
            const extents = Qt.vector3d(4, 8, 4)
            tryCompare(navigation, "status", NavigationSystem.Ready)
            verify(!navigation.findNearestPoly(smallSize, start, extents).ref)

            queryFilter.includeFlags = 0x02
            const from = navigation.findNearestPoly(smallSize, start, extents, queryFilter)
            const to = navigation.findNearestPoly(smallSize, end, extents, queryFilter)
            verify(from.ref)
            verify(to.ref)
            const path = navigation.findPath(smallSize, from.ref, to.ref, from.position, to.position, 256,
                                             queryFilter)
            verify(path.refs.length > 0)
            compare(path.partial, false)
            verify(navigation.findRandomPoint(smallSize, queryFilter).ref)
            verify(!navigation.findRandomPoint(smallSize).ref)
            verify(navigation.findRandomPointAroundCircle(smallSize, from.ref, start, 2, queryFilter).ref)

            queryFilter.excludeFlags = 0x02
            verify(!navigation.findNearestPoly(smallSize, start, extents, queryFilter).ref)

            queryFilter.includeFlags = 0x01
            queryFilter.excludeFlags = 0
            navMesh.flags = 0x01
            navMesh.geometry = null
            navigation.agentSizes = []
            wait(50)
            compare(navigation.status, NavigationSystem.Null)
        }
    }
}
