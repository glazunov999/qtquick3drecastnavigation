import QtQuick
import QtQuick3D
import QtQuick3D.Helpers
import QtQuick3D.RecastNavigation

Window {
    id: window
    width: 1280
    height: 720
    visible: true
    title: "recastdemo"

    property vector3d crowdTarget
    property bool running: true

    function agentRoute(agent) {
        const pick = Qt.vector3d(4, 8, 4)
        const nearestStart = navigation.findNearestPoly(agent.agentSize, agent.position, pick)
        const nearestEnd = navigation.findNearestPoly(agent.agentSize, crowdTarget, pick)
        if (!nearestStart.ref || !nearestEnd.ref)
            return []

        const corridor = navigation.findPath(agent.agentSize, nearestStart.ref, nearestEnd.ref,
                                              nearestStart.position, nearestEnd.position)
        if (corridor.refs.length === 0)
            return []

        let endPos = nearestEnd.position
        if (corridor.partial) {
            const clamped = navigation.getClosestPointOnPoly(agent.agentSize,
                                                              corridor.refs[corridor.refs.length - 1],
                                                              nearestEnd.position)
            endPos = clamped.position
        }

        const straight = navigation.findStraightPath(agent.agentSize, nearestStart.position, endPos, corridor.refs)
        let points = []
        for (let i = 0; i < straight.points.length; ++i) {
            const point = straight.points[i]
            points.push(Qt.vector3d(point.x, point.y + agent.height * 0.5, point.z))
        }
        return points
    }

    NavigationAgentSize {
        id: size
        diameter: 1.2
        height: 2
    }

    NavigationSystem {
        id: navigation
        viewport: viewport.scene
        cellSize: 0.3
        cellHeight: 0.2
        agentHeight: size.height
        agentDiameter: size.diameter
        agentMaxClimb: 0.9
        agentMaxSlope: 45
        maxAgents: 128
        agentSizes: [size]
    }

    Shortcut {
        sequence: "Space"
        autoRepeat: false
        onActivated: window.running = !window.running
    }

    FrameAnimation {
        running: true
        onTriggered: {
            if (window.running)
                navigation.advanceCrowd(frameTime)
            targetLineMesh.updateLines()
        }
    }

    View3D {
        id: viewport
        anchors.fill: parent

        environment: SceneEnvironment {
            clearColor: "#d6dbdf"
            backgroundMode: SceneEnvironment.Color
        }

        PerspectiveCamera {
            id: camera
            // as RecastDemo resetCamera
            property vector3d boundsMin: Qt.vector3d(-25.015216827, -0.002705861, -90.041275024)
            property vector3d boundsMax: Qt.vector3d(49.305145264, 40.176586151, 8.891200066)
            property vector3d boundsCenter: Qt.vector3d((boundsMin.x + boundsMax.x) * 0.5,
                                                         (boundsMin.y + boundsMax.y) * 0.5,
                                                         (boundsMin.z + boundsMax.z) * 0.5)
            property real viewDistance: {
                const size = boundsMax.minus(boundsMin)
                return Math.sqrt(size.x * size.x + size.y * size.y + size.z * size.z) * 0.5
            }

            position: boundsCenter.plus(Qt.vector3d(viewDistance, viewDistance, viewDistance))
            eulerRotation: Qt.vector3d(-45, 45, 0)
            fieldOfView: 50
            clipNear: 1
            clipFar: viewDistance * 3
        }

        DirectionalLight {
            eulerRotation.x: -45
            eulerRotation.y: 45
            ambientColor: "#ffffff"
        }

        Dungeon {}

        NavigationMesh {
            source: "meshes/dungeon.mesh"
        }

        Node {
            id: agents
        }

        Component {
            id: agentComponent
            CrowdAgent {
                id: agent
                agentSize: size
                diameter: navigation.agentDiameter
                height: navigation.agentHeight
                collisionQueryRange: diameter * 4
                pathOptimizationRange: diameter * 15

                Model {
                    y: agent.height * 0.5
                    pickable: true
                    geometry: CylinderGeometry {
                        radius: agent.diameter / 2
                        length: agent.height
                        asynchronous: false
                    }
                    materials: PrincipledMaterial {
                        baseColor: "#2f6fed"
                    }
                }
            }
        }

        Model {
            id: targetMarker
            property real agentDiameter: navigation.agentDiameter
            property real agentHeight: navigation.agentHeight
            visible: false
            pickable: true
            geometry: CylinderGeometry {
                radius: targetMarker.agentDiameter / 2
                length: targetMarker.agentHeight
                asynchronous: false
            }
            materials: PrincipledMaterial {
                baseColor: "red"
            }
        }

        Model {
            id: targetLines
            visible: targetMarker.visible
            geometry: ProceduralMesh {
                id: targetLineMesh
                primitiveMode: ProceduralMesh.Lines

                function updateLines() {
                    if (!targetMarker.visible) {
                        positions = []
                        return
                    }

                    let points = []
                    const dash = 2
                    const gap = 1
                    for (let i = 0; i < agents.children.length; ++i) {
                        const route = agentRoute(agents.children[i])
                        for (let segment = 0; segment + 1 < route.length; ++segment) {
                            const start = route[segment]
                            const end = route[segment + 1]
                            const delta = end.minus(start)
                            const length = delta.length()
                            if (length <= 0)
                                continue

                            const direction = delta.times(1 / length)
                            let traveled = 0
                            while (traveled < length) {
                                const dashEnd = Math.min(traveled + dash, length)
                                points.push(start.plus(direction.times(traveled)))
                                points.push(start.plus(direction.times(dashEnd)))
                                traveled += dash + gap
                            }
                        }
                    }
                    positions = points
                }
            }
            materials: PrincipledMaterial {
                baseColor: "white"
                lighting: PrincipledMaterial.NoLighting
                lineWidth: 2
            }
        }
    }

    WasdController {
        anchors.fill: parent
        controlledObject: camera
        forwardSpeed: 0.22
        backSpeed: 0.22
        leftSpeed: 0.22
        rightSpeed: 0.22
        upSpeed: 0.22
        downSpeed: 0.22

        TapHandler {
            id: clickHandler
            acceptedButtons: Qt.LeftButton | Qt.RightButton
            onTapped: (eventPoint, button) => {
                const hit = viewport.pick(eventPoint.position.x, eventPoint.position.y)
                if (!hit.objectHit)
                    return
                const hitPosition = hit.scenePosition
                const modifiers = clickHandler.point.modifiers
                if (button === Qt.LeftButton && (modifiers & Qt.ShiftModifier)) {
                    let node = hit.objectHit
                    while (node) {
                        if (node === targetMarker) {
                            targetMarker.visible = false
                            return
                        }
                        if (node.parent === agents) {
                            node.destroy()
                            return
                        }
                        node = node.parent
                    }
                    return
                }
                if (button === Qt.LeftButton) {
                    const agent = agentComponent.createObject(agents, { position: hitPosition })
                    if (agent && targetMarker.visible)
                        agent.target = crowdTarget
                    return
                }

                crowdTarget = hitPosition
                targetMarker.position = Qt.vector3d(hitPosition.x,
                                                     hitPosition.y + targetMarker.agentHeight * 0.5,
                                                     hitPosition.z)
                targetMarker.visible = true
                for (let i = 0; i < agents.children.length; ++i)
                    agents.children[i].target = hitPosition
            }
        }
    }

    Rectangle {
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.margins: 12
        radius: 6
        color: "#cc10141d"
        width: controlsHint.implicitWidth + 24
        height: controlsHint.implicitHeight + 16

        Text {
            id: controlsHint
            anchors.centerIn: parent
            color: "#e8ecef"
            font.pixelSize: 13
            text: "WASD: Move Camera, Drag LMB: Look\n"
                  + "LMB: Add Agent\n"
                  + "RMB: Set Target\n"
                  + "Shift+LMB: Remove Agent/Target\n"
                  + "Space: " + (window.running ? "RUNNING" : "PAUSED")
        }
    }
}
