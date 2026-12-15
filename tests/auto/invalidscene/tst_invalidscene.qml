import QtQuick
import QtQuick3D
import QtQuick3D.RecastNavigation
import QtTest

Item {
    width: 640
    height: 480
    visible: true

    NavigationSystem {
        id: navigationA
        scene: scene
        viewport: viewA.scene
    }

    NavigationSystem {
        id: navigationB
        viewport: viewB.scene
    }

    View3D {
        id: viewA
        width: parent.width / 2
        height: parent.height
        PerspectiveCamera { position: Qt.vector3d(0, 5, 10) }
        Node {
            id: scene
            NavigationMesh {}
        }
    }

    View3D {
        id: viewB
        width: parent.width / 2
        height: parent.height
        x: parent.width / 2
    }

    TestCase {
        name: "invalidScene"
        when: windowShown

        function test_secondSystemDoesNotTakeTheScene() {
            compare(navigationA.scene, scene)
            compare(navigationA.viewport, viewA.scene)
            compare(navigationB.scene, null)

            ignoreWarning(new RegExp("Scene is already associated with a NavigationSystem"))
            navigationB.scene = scene
            compare(navigationB.scene, scene)
            compare(navigationA.scene, scene)
            wait(50)
        }
    }
}
