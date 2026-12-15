import QtQuick
import QtQuick3D
import QtQuick3D.RecastNavigation
import QtTest

Item {
    width: 640
    height: 480
    visible: true

    NavigationSystem { id: navigationA; scene: sceneA }
    NavigationSystem { id: navigationB; scene: sceneB }
    NavigationSystem { id: navigationC; scene: sceneC }
    NavigationSystem { id: navigationD; scene: sceneD }

    View3D {
        width: parent.width / 2
        height: parent.height / 2
        PerspectiveCamera { position: Qt.vector3d(0, 5, 10) }
        Node { id: sceneA; NavigationMesh {} }
    }

    View3D {
        width: parent.width / 2
        height: parent.height / 2
        x: parent.width / 2
        PerspectiveCamera { position: Qt.vector3d(0, 5, 10) }
        Node { id: sceneB; NavigationMesh {} }
    }

    View3D {
        width: parent.width / 2
        height: parent.height / 2
        y: parent.height / 2
        PerspectiveCamera { position: Qt.vector3d(0, 5, 10) }
        Node { id: sceneC; NavigationMesh {} }
    }

    View3D {
        width: parent.width / 2
        height: parent.height / 2
        x: parent.width / 2
        y: parent.height / 2
        PerspectiveCamera { position: Qt.vector3d(0, 5, 10) }
        Node { id: sceneD; NavigationMesh {} }
    }

    TestCase {
        name: "multiScene"
        when: windowShown

        function test_eachSystemKeepsItsScene() {
            compare(navigationA.scene, sceneA)
            compare(navigationB.scene, sceneB)
            compare(navigationC.scene, sceneC)
            compare(navigationD.scene, sceneD)
            wait(50)
        }
    }
}
