import QtQuick
import QtQuick3D

Node {
    id: root
    objectName: "Root"

    PrincipledMaterial {
        id: defaultMaterial_material
        objectName: "DefaultMaterial"
        baseColor: "#ff999999"
        indexOfRefraction: 1
    }

    Node {
        id: dungeon_obj
        objectName: "dungeon.obj"
        Model {
            id: defaultobject
            objectName: "defaultobject"
            source: "meshes/dungeon.mesh"
            pickable: true
            materials: [
                defaultMaterial_material
            ]
        }
    }
}
