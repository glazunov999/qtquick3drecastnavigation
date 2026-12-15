import QtQuick
import QtQuick3D
import QtQuick3D.RecastNavigation
import QtTest
import TriangleGeometry

Item {
    width: 640
    height: 480
    visible: true

    NavigationAgentSize {
        id: person
        diameter: 0.8
        height: 1.8
    }

    NavigationSystem {
        id: navigation
        scene: scene
        agentSizes: [person]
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

            CrowdAgent {
                id: agent
            }

            CrowdAgent {
                id: walker
                position: Qt.vector3d(2, 0, 2)
            }

            CrowdAgent {
                id: barred
                position: Qt.vector3d(2, 0, 8)
                filter: barringFilter
            }
        }
    }

    SignalSpy {
        id: diameterSpy
        target: agent
        signalName: "diameterChanged"
    }

    SignalSpy {
        id: turnsSpy
        target: agent
        signalName: "anticipateTurnsChanged"
    }

    SignalSpy {
        id: targetSpy
        target: agent
        signalName: "targetChanged"
    }

    SignalSpy {
        id: filterSpy
        target: agent
        signalName: "filterChanged"
    }

    NavigationQueryFilter {
        id: barringFilter
        includeFlags: 0x02
    }

    NavigationQueryFilter {
        id: openFilter
    }

    Component {
        id: filterComponent
        NavigationQueryFilter {}
    }

    TestCase {
        name: "Crowd"
        when: windowShown

        function test_defaults() {
            fuzzyCompare(agent.diameter, 0.8, 0.0001)
            fuzzyCompare(agent.height, 1.8, 0.0001)
            fuzzyCompare(agent.maxSpeed, 3.5, 0.0001)
            fuzzyCompare(agent.maxAcceleration, 8, 0.0001)
            fuzzyCompare(agent.collisionQueryRange, 3.2, 0.0001)
            fuzzyCompare(agent.pathOptimizationRange, 12, 0.0001)
            fuzzyCompare(agent.separationWeight, 2, 0.0001)
            compare(agent.anticipateTurns, true)
            compare(agent.obstacleAvoidance, true)
            compare(agent.obstacleAvoidanceType, 0)
            compare(agent.optimizeVisibility, true)
            compare(agent.optimizeTopology, true)
            compare(agent.separation, false)
            compare(agent.target, Qt.vector3d(0, 0, 0))
        }

        function test_properties() {
            diameterSpy.clear()
            agent.diameter = 1
            fuzzyCompare(agent.diameter, 1, 0.0001)
            compare(diameterSpy.count, 1)
            agent.diameter = 1
            compare(diameterSpy.count, 1)
            agent.diameter = 0.8

            turnsSpy.clear()
            agent.anticipateTurns = false
            compare(agent.anticipateTurns, false)
            compare(turnsSpy.count, 1)
            agent.anticipateTurns = false
            compare(turnsSpy.count, 1)
            agent.anticipateTurns = true

            targetSpy.clear()
            agent.target = Qt.vector3d(1, 2, 3)
            compare(agent.target, Qt.vector3d(1, 2, 3))
            compare(targetSpy.count, 1)
            agent.target = Qt.vector3d(1, 2, 3)
            compare(targetSpy.count, 1)
            agent.target = Qt.vector3d(0, 0, 0)
            compare(targetSpy.count, 2)
        }

        function test_rejectedValues() {
            const range = agent.collisionQueryRange
            const optimization = agent.pathOptimizationRange
            const weight = agent.separationWeight
            const avoidanceType = agent.obstacleAvoidanceType

            ignoreWarning(new RegExp("collisionQueryRange"))
            agent.collisionQueryRange = -1
            fuzzyCompare(agent.collisionQueryRange, range, 0.0001)

            ignoreWarning(new RegExp("pathOptimizationRange"))
            agent.pathOptimizationRange = -1
            fuzzyCompare(agent.pathOptimizationRange, optimization, 0.0001)

            ignoreWarning(new RegExp("separationWeight"))
            agent.separationWeight = -1
            fuzzyCompare(agent.separationWeight, weight, 0.0001)

            ignoreWarning(new RegExp("obstacleAvoidanceType"))
            agent.obstacleAvoidanceType = -1
            compare(agent.obstacleAvoidanceType, avoidanceType)
            ignoreWarning(new RegExp("obstacleAvoidanceType"))
            agent.obstacleAvoidanceType = 8
            compare(agent.obstacleAvoidanceType, avoidanceType)
        }

        function test_walk() {
            navMesh.geometry = ground
            const pickExtents = Qt.vector3d(4, 8, 4)
            tryVerify(function() {
                return navigation.findNearestPoly(person, Qt.vector3d(2, 0, 2), pickExtents).ref
            })

            const parked = Qt.vector3d(walker.position.x, walker.position.y, walker.position.z)
            navigation.advanceCrowd(0)
            fuzzyCompare(walker.position.x, parked.x, 0.001)
            fuzzyCompare(walker.position.z, parked.z, 0.001)

            const goal = Qt.vector3d(8, 0, 8)
            const initial = Math.hypot(goal.x - parked.x, goal.z - parked.z)
            walker.target = goal
            tryVerify(function() {
                navigation.advanceCrowd(0.5)
                const moved = Math.hypot(walker.position.x - parked.x, walker.position.z - parked.z)
                const remain = Math.hypot(goal.x - walker.position.x, goal.z - walker.position.z)
                return moved > 0.3 && remain < initial
            })
            verify(walker.position.x >= -1 && walker.position.x <= 11)
            verify(walker.position.z >= -1 && walker.position.z <= 11)
            fuzzyCompare(walker.position.y, 0, 0.5)

            navMesh.geometry = null
            wait(50)
        }

        function test_filter() {
            compare(agent.filter, null)
            filterSpy.clear()

            agent.filter = openFilter
            compare(agent.filter, openFilter)
            compare(filterSpy.count, 1)
            agent.filter = openFilter
            compare(filterSpy.count, 1)

            const passing = filterComponent.createObject(null)
            agent.filter = passing
            compare(filterSpy.count, 2)
            passing.destroy()
            tryCompare(agent, "filter", null)
            compare(filterSpy.count, 3)
        }

        function test_filteredWalk() {
            navMesh.geometry = ground
            const pickExtents = Qt.vector3d(4, 8, 4)
            tryVerify(function() {
                return navigation.findNearestPoly(person, Qt.vector3d(2, 0, 8), pickExtents).ref
            })

            const parked = Qt.vector3d(barred.position.x, barred.position.y, barred.position.z)
            barred.target = Qt.vector3d(8, 0, 8)
            for (let i = 0; i < 10; ++i)
                navigation.advanceCrowd(0.5)
            fuzzyCompare(barred.position.x, parked.x, 0.001)
            fuzzyCompare(barred.position.z, parked.z, 0.001)

            navMesh.geometry = null
            wait(50)

            barred.filter = openFilter
            navMesh.geometry = ground
            tryVerify(function() {
                return navigation.findNearestPoly(person, Qt.vector3d(2, 0, 8), pickExtents).ref
            })
            tryVerify(function() {
                navigation.advanceCrowd(0.5)
                return Math.hypot(barred.position.x - parked.x, barred.position.z - parked.z) > 0.3
            })

            barred.filter = barringFilter
            navMesh.geometry = null
            wait(50)
        }
    }
}
