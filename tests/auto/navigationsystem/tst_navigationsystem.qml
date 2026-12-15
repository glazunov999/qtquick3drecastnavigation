import QtQuick
import QtQuick3D
import QtQuick3D.RecastNavigation
import QtTest

Item {
    width: 640
    height: 480
    visible: true

    View3D {
        id: view
        anchors.fill: parent

        environment: SceneEnvironment {
            clearColor: "#151a3f"
            backgroundMode: SceneEnvironment.Color
        }

        PerspectiveCamera {
            position: Qt.vector3d(0, 5, 10)
        }

        Node {
            id: scene
            NavigationMesh {}
        }
    }

    NavigationSystem {
        id: navigation
    }

    SignalSpy {
        id: sceneSpy
        target: navigation
        signalName: "sceneChanged"
    }

    SignalSpy {
        id: viewportSpy
        target: navigation
        signalName: "viewportChanged"
    }

    SignalSpy {
        id: cellSizeSpy
        target: navigation
        signalName: "cellSizeChanged"
    }

    SignalSpy {
        id: tileSizeSpy
        target: navigation
        signalName: "tileSizeChanged"
    }

    TestCase {
        name: "NavigationSystem"
        when: windowShown

        function test_defaults() {
            fuzzyCompare(navigation.cellSize, 0.25, 0.0001)
            fuzzyCompare(navigation.cellHeight, 0.1, 0.0001)
            compare(navigation.tileSize, 32)
            fuzzyCompare(navigation.agentHeight, 1.8, 0.0001)
            fuzzyCompare(navigation.agentDiameter, 0.8, 0.0001)
            fuzzyCompare(navigation.agentMaxClimb, 0.4, 0.0001)
            fuzzyCompare(navigation.agentMaxSlope, 45, 0.0001)
            compare(navigation.maxAgents, 32)
            compare(navigation.agentSizes.length, 0)
            compare(navigation.status, NavigationSystem.Null)
            compare(navigation.scene, null)
            compare(navigation.viewport, null)
        }

        function test_sceneAndViewport() {
            sceneSpy.clear()
            viewportSpy.clear()

            navigation.scene = scene
            navigation.viewport = scene
            compare(navigation.scene, scene)
            compare(navigation.viewport, scene)
            compare(sceneSpy.count, 1)
            compare(viewportSpy.count, 1)

            navigation.scene = scene
            navigation.viewport = scene
            compare(sceneSpy.count, 1)
            compare(viewportSpy.count, 1)

            wait(50)
        }

        function test_cellSize() {
            cellSizeSpy.clear()
            navigation.cellSize = 0.5
            fuzzyCompare(navigation.cellSize, 0.5, 0.0001)
            compare(cellSizeSpy.count, 1)

            navigation.cellSize = 0.5
            compare(cellSizeSpy.count, 1)

            navigation.cellSize = 0.25
        }

        function test_tileSize() {
            tileSizeSpy.clear()
            navigation.tileSize = 48
            compare(navigation.tileSize, 48)
            compare(tileSizeSpy.count, 1)

            navigation.tileSize = 48
            compare(tileSizeSpy.count, 1)

            navigation.tileSize = 0
            compare(navigation.tileSize, 48)
            compare(tileSizeSpy.count, 1)

            navigation.tileSize = 32
        }
    }
}
