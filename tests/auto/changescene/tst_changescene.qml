import QtQuick
import QtQuick3D
import QtQuick3D.RecastNavigation
import QtTest

Item {
    width: 640
    height: 480
    visible: true

    NavigationSystem {
        id: navigation
        scene: sceneA
    }

    View3D {
        width: parent.width / 2
        height: parent.height
        PerspectiveCamera { position: Qt.vector3d(0, 5, 10) }
        Node {
            id: sceneA
            NavigationMesh {}
        }
    }

    View3D {
        width: parent.width / 2
        height: parent.height
        x: parent.width / 2
        PerspectiveCamera { position: Qt.vector3d(0, 5, 10) }
        Node {
            id: sceneB
            NavigationMesh {}
        }
    }

    SignalSpy {
        id: sceneSpy
        target: navigation
        signalName: "sceneChanged"
    }

    TestCase {
        name: "changeScene"
        when: windowShown

        function test_switchScenes() {
            compare(navigation.scene, sceneA)
            sceneSpy.clear()

            navigation.scene = sceneB
            compare(navigation.scene, sceneB)
            compare(sceneSpy.count, 1)
            wait(50)

            navigation.scene = sceneA
            compare(navigation.scene, sceneA)
            compare(sceneSpy.count, 2)
            wait(50)

            navigation.scene = null
            compare(navigation.scene, null)
            compare(sceneSpy.count, 3)
        }
    }
}
