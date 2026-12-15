import QtQuick
import QtQuick3D
import QtQuick3D.RecastNavigation
import QtTest

Item {
    width: 640
    height: 480
    visible: true

    NavigationSystem {
        scene: sceneA
    }

    NavigationSystem {
        scene: sceneB
    }

    View3D {
        width: parent.width / 2
        height: parent.height

        PerspectiveCamera { position: Qt.vector3d(0, 5, 10) }

        Node {
            id: sceneA
        }
    }

    View3D {
        width: parent.width / 2
        height: parent.height
        x: parent.width / 2

        PerspectiveCamera { position: Qt.vector3d(0, 5, 10) }

        Node {
            id: sceneB
        }
    }

    Component {
        id: meshComponent
        NavigationMesh {}
    }

    TestCase {
        name: "NavigationNode"
        when: windowShown

        function test_reparent() {
            let mesh = meshComponent.createObject(sceneA)
            verify(mesh)
            compare(mesh.parent, sceneA)

            mesh.position = Qt.vector3d(1, 0, 2)
            compare(mesh.position, Qt.vector3d(1, 0, 2))

            mesh.parent = sceneB
            compare(mesh.parent, sceneB)
            wait(50)

            mesh.destroy()
            wait(50)
        }

        function test_createDelete() {
            for (let i = 0; i < 20; ++i) {
                let mesh = meshComponent.createObject(sceneA)
                verify(mesh)
                mesh.destroy()
            }
            wait(50)
        }
    }
}
