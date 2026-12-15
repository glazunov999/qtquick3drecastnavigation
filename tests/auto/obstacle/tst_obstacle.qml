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
        agentSizes: [person]
    }

    NavigationAgentSize {
        id: person
        diameter: 0.5
        height: 1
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

            Node {
                id: obstacleRoot
            }
        }

        Node {
            id: loose

            NavigationBoxObstacle {
                id: box
            }

            NavigationCylinderObstacle {
                id: cylinder
            }

            NavigationOrientedBoxObstacle {
                id: oriented
            }

            NavigationMeshObstacle {
                id: meshObstacle
            }
        }
    }

    NavigationQueryFilter {
        id: clipFilter
        excludeFlags: 0x02
    }

    NavigationQueryFilter {
        id: costlyFilter
        areaCosts: [1, 1, 100]
    }

    Component {
        id: flaggedWallComponent
        NavigationBoxObstacle {
            extents: Qt.vector3d(16, 3, 1)
            position: Qt.vector3d(5, 1.5, 5)
            flags: 0x02
        }
    }

    Component {
        id: patchComponent
        NavigationBoxObstacle {
            extents: Qt.vector3d(6, 3, 2)
            position: Qt.vector3d(5, 1.5, 5)
            area: 2
        }
    }

    Component {
        id: meshWallComponent
        NavigationMeshObstacle {
            source: "#Cube"
            position: Qt.vector3d(5, 1.5, 5)
            scale: Qt.vector3d(0.16, 0.03, 0.01)
        }
    }

    Component {
        id: wallComponent
        NavigationBoxObstacle {
            extents: Qt.vector3d(16, 3, 1)
            position: Qt.vector3d(5, 1.5, 5)
        }
    }

    Component {
        id: cylinderComponent
        NavigationCylinderObstacle {
            diameter: 3
            height: 2
            position: Qt.vector3d(5, 0, 5)
        }
    }

    Component {
        id: gateComponent
        NavigationOrientedBoxObstacle {
            extents: Qt.vector3d(16, 3, 0.4)
            position: Qt.vector3d(5, 1.5, 5)
        }
    }

    SignalSpy {
        id: boxSpy
        target: box
        signalName: "needsRebuild"
    }

    SignalSpy {
        id: cylinderSpy
        target: cylinder
        signalName: "needsRebuild"
    }

    SignalSpy {
        id: orientedSpy
        target: oriented
        signalName: "needsRebuild"
    }

    SignalSpy {
        id: meshSpy
        target: meshObstacle
        signalName: "needsRebuild"
    }

    SignalSpy {
        id: sourceSpy
        target: meshObstacle
        signalName: "sourceChanged"
    }

    function waitReady() {
        testCase.tryVerify(function() { return navigation.status === NavigationSystem.Ready })
    }

    function reaches(start, end, filter) {
        const path = corridor(start, end, filter)
        return path.refs.length > 0 && !path.partial
    }

    function corridor(start, end, filter) {
        const pick = Qt.vector3d(2, 4, 2)
        const from = navigation.findNearestPoly(person, start, pick, filter)
        const to = navigation.findNearestPoly(person, end, pick, filter)
        if (!from.ref || !to.ref)
            return { refs: [], partial: false }
        return navigation.findPath(person, from.ref, to.ref, from.position, to.position, 256, filter)
    }

    function polyAt(point) {
        return navigation.findNearestPoly(person, point, Qt.vector3d(0.4, 4, 0.4)).ref
    }

    function crossesArea(path, area) {
        return path.refs.some(ref => navigation.getPolyArea(person, ref) === area)
    }

    function clearance(point, pick) {
        const nearest = navigation.findNearestPoly(person, point, pick)
        if (!nearest.ref)
            return Infinity
        return Math.hypot(nearest.position.x - point.x, nearest.position.z - point.z)
    }

    function beginGround() {
        navMesh.geometry = ground
        waitReady()
    }

    function endGround() {
        navMesh.geometry = null
        testCase.tryVerify(function() { return navigation.status === NavigationSystem.Null })
    }

    TestCase {
        id: testCase
        name: "NavigationObstacle"
        when: windowShown

        function test_box() {
            compare(box.extents, Qt.vector3d(1, 1, 1))
            boxSpy.clear()

            box.extents = Qt.vector3d(2, 3, 4)
            compare(box.extents, Qt.vector3d(2, 3, 4))
            compare(boxSpy.count, 1)

            box.extents = Qt.vector3d(2, 3, 4)
            compare(boxSpy.count, 1)

            ignoreWarning("Warning: 'extents' must be greater than zero, ignored")
            box.extents = Qt.vector3d(0, 1, 1)
            compare(box.extents, Qt.vector3d(2, 3, 4))

            box.position = Qt.vector3d(1, 0, 2)
            compare(boxSpy.count, 2)
            box.extents = Qt.vector3d(1, 1, 1)
            box.position = Qt.vector3d(0, 0, 0)
        }

        function test_boxBlocksCorridor() {
            beginGround()
            const south = Qt.vector3d(2, 0, 2)
            const north = Qt.vector3d(2, 0, 8)
            verify(reaches(south, north))

            const wall = wallComponent.createObject(obstacleRoot)
            testCase.tryVerify(function() { return !reaches(south, north) })
            verify(navigation.findNearestPoly(person, north, Qt.vector3d(2, 4, 2)).ref)

            wall.destroy()
            testCase.tryVerify(function() { return reaches(south, north) })
            endGround()
        }

        function test_cylinder() {
            compare(cylinder.diameter, 1)
            compare(cylinder.height, 1)
            cylinderSpy.clear()

            cylinder.diameter = 1.6
            cylinder.height = 2
            compare(cylinder.diameter, 1.6)
            compare(cylinder.height, 2)
            compare(cylinderSpy.count, 2)

            ignoreWarning("Warning: 'diameter' must be greater than zero, ignored")
            cylinder.diameter = 0
            compare(cylinder.diameter, 1.6)
            ignoreWarning("Warning: 'height' must be greater than zero, ignored")
            cylinder.height = -1
            compare(cylinder.height, 2)

            cylinder.diameter = 1
            cylinder.height = 1
        }

        function test_cylinderClearsCenter() {
            beginGround()
            const center = Qt.vector3d(5, 0, 5)
            const pick = Qt.vector3d(0.8, 4, 0.8)
            verify(navigation.findNearestPoly(person, center, pick).ref)

            const pillar = cylinderComponent.createObject(obstacleRoot)
            testCase.tryVerify(function() { return clearance(center, pick) > 1.4 })
            verify(reaches(Qt.vector3d(1, 0, 1), Qt.vector3d(1, 0, 8)))

            pillar.destroy()
            testCase.tryVerify(function() { return clearance(center, pick) < 0.1 })
            endGround()
        }

        function test_orientedBox() {
            compare(oriented.extents, Qt.vector3d(1, 1, 1))
            orientedSpy.clear()
            oriented.extents = Qt.vector3d(2, 2, 3)
            compare(oriented.extents, Qt.vector3d(2, 2, 3))
            compare(orientedSpy.count, 1)
            ignoreWarning("Warning: 'extents' must be greater than zero, ignored")
            oriented.extents = Qt.vector3d(1, 0, 1)
            compare(oriented.extents, Qt.vector3d(2, 2, 3))
            oriented.extents = Qt.vector3d(1, 1, 1)

            beginGround()
            const gate = gateComponent.createObject(obstacleRoot)
            testCase.tryVerify(function() { return !reaches(Qt.vector3d(5, 0, 2), Qt.vector3d(5, 0, 8)) })
            verify(reaches(Qt.vector3d(2, 0, 2), Qt.vector3d(8, 0, 2)))

            gate.eulerRotation = Qt.vector3d(0, 90, 0)
            testCase.tryVerify(function() { return !reaches(Qt.vector3d(2, 0, 5), Qt.vector3d(8, 0, 5)) })
            verify(reaches(Qt.vector3d(2, 0, 2), Qt.vector3d(2, 0, 8)))

            gate.destroy()
            testCase.tryVerify(function() { return reaches(Qt.vector3d(5, 0, 2), Qt.vector3d(5, 0, 8)) })
            endGround()
        }

        function test_flagsAreaEnabled() {
            compare(box.flags, 0)
            compare(box.area, -1)
            compare(box.enabled, true)
            boxSpy.clear()

            box.flags = 0x02
            box.area = 5
            box.enabled = false
            compare(box.flags, 0x02)
            compare(box.area, 5)
            compare(box.enabled, false)
            compare(boxSpy.count, 3)

            box.flags = 0x02
            box.area = 5
            box.enabled = false
            compare(boxSpy.count, 3)

            ignoreWarning("Warning: 'flags' must fit in 16 bits, ignored")
            box.flags = 0x10000
            compare(box.flags, 0x02)
            ignoreWarning("Warning: 'area' must be -1 to 63, ignored")
            box.area = 64
            compare(box.area, 5)
            ignoreWarning("Warning: 'area' must be -1 to 63, ignored")
            box.area = -2
            compare(box.area, 5)

            box.flags = 0
            box.area = -1
            box.enabled = true
        }

        function test_disabledObstacleIsGone() {
            beginGround()
            const south = Qt.vector3d(2, 0, 2)
            const north = Qt.vector3d(2, 0, 8)
            const wall = wallComponent.createObject(obstacleRoot)
            testCase.tryVerify(function() { return !reaches(south, north) })

            wall.enabled = false
            testCase.tryVerify(function() { return reaches(south, north) })
            wall.enabled = true
            testCase.tryVerify(function() { return !reaches(south, north) })

            wall.destroy()
            testCase.tryVerify(function() { return reaches(south, north) })
            endGround()
        }

        function test_flaggedObstacleMarks() {
            beginGround()
            const south = Qt.vector3d(2, 0, 2)
            const north = Qt.vector3d(2, 0, 8)
            const under = Qt.vector3d(5, 0, 5)
            compare(navigation.getPolyFlags(person, polyAt(under)), 0x01)
            compare(navigation.getPolyFlags(person, 0), undefined)

            const wall = flaggedWallComponent.createObject(obstacleRoot)
            testCase.tryVerify(function() { return navigation.getPolyFlags(person, polyAt(under)) === 0x03 })
            compare(navigation.getPolyFlags(person, polyAt(south)), 0x01)
            verify(reaches(south, north))
            verify(!reaches(south, north, clipFilter))
            verify(reaches(south, Qt.vector3d(8, 0, 2), clipFilter))

            wall.destroy()
            testCase.tryVerify(function() { return reaches(south, north, clipFilter) })
            compare(navigation.getPolyFlags(person, polyAt(under)), 0x01)
            endGround()
        }

        function test_areaObstacleCosts() {
            beginGround()
            const south = Qt.vector3d(5, 0, 2)
            const north = Qt.vector3d(5, 0, 8)
            const under = Qt.vector3d(5, 0, 5)
            compare(navigation.getPolyArea(person, polyAt(under)), 0)
            compare(navigation.getPolyArea(person, 0), undefined)

            const patch = patchComponent.createObject(obstacleRoot)
            testCase.tryVerify(function() { return navigation.getPolyArea(person, polyAt(under)) === 2 })
            compare(navigation.getPolyFlags(person, polyAt(under)), 0x01)
            compare(navigation.getPolyArea(person, polyAt(south)), 0)

            const straight = corridor(south, north)
            verify(straight.refs.length > 0 && !straight.partial)
            verify(crossesArea(straight, 2))

            const around = corridor(south, north, costlyFilter)
            verify(around.refs.length > 0 && !around.partial)
            verify(!crossesArea(around, 2))

            patch.destroy()
            testCase.tryVerify(function() { return navigation.getPolyArea(person, polyAt(under)) === 0 })
            endGround()
        }

        function test_meshObstacle() {
            compare(meshObstacle.source, "")
            meshSpy.clear()
            sourceSpy.clear()

            meshObstacle.source = "#Cube"
            compare(meshObstacle.source, "#Cube")
            compare(sourceSpy.count, 1)
            compare(meshSpy.count, 1)
            meshObstacle.source = "#Cube"
            compare(sourceSpy.count, 1)
            meshObstacle.source = ""

            beginGround()
            const south = Qt.vector3d(2, 0, 2)
            const north = Qt.vector3d(2, 0, 8)
            verify(reaches(south, north))

            const wall = meshWallComponent.createObject(obstacleRoot)
            testCase.tryVerify(function() { return !reaches(south, north) })
            verify(reaches(south, Qt.vector3d(8, 0, 2)))

            wall.flags = 0x02
            testCase.tryVerify(function() { return reaches(south, north) })
            verify(!reaches(south, north, clipFilter))
            compare(navigation.getPolyFlags(person, polyAt(Qt.vector3d(5, 0, 5))), 0x03)

            wall.eulerRotation = Qt.vector3d(0, 90, 0)
            testCase.tryVerify(function() { return reaches(south, north, clipFilter) })
            verify(!reaches(Qt.vector3d(2, 0, 5), Qt.vector3d(8, 0, 5), clipFilter))

            wall.destroy()
            testCase.tryVerify(function() { return reaches(Qt.vector3d(2, 0, 5), Qt.vector3d(8, 0, 5), clipFilter) })
            endGround()
        }
    }
}
