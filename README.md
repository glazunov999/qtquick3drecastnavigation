# Qt Quick 3D Recast Navigation

Qt Quick 3D Recast Navigation provides a high-level API for navigation in Qt Quick 3D scenes, built on [Recast & Detour](https://github.com/recastnavigation/recastnavigation). It builds a navigation mesh from the scene and supports pathfinding queries, crowds of agents with local steering, and dynamic obstacles that rebuild the navigation mesh around them.

## Building

The module is built like any other Qt module repository, against a Qt installation of the version given in `.cmake.conf`:

```bash
cmake -B build -G Ninja -DCMAKE_PREFIX_PATH=/path/to/Qt/6.12.0/gcc_64
cmake --build build --parallel
cmake --install build
```

After that the module is available as `import QtQuick3D.RecastNavigation` in QML and as `find_package(Qt6 COMPONENTS Quick3DRecastNavigation)` in CMake. Pass `-DQT_BUILD_EXAMPLES=ON` to build the `recastdemo` example and `-DQT_BUILD_TESTS=ON` to build the tests.

## Reporting Issues

If you encounter any issues while using Qt Quick 3D Recast Navigation, you can report them on the [GitHub issue tracker](https://github.com/glazunov999/qtquick3drecastnavigation/issues).

## License

Qt Quick 3D Recast Navigation is available under the [MIT License](LICENSE). It bundles [recastnavigation](https://github.com/recastnavigation/recastnavigation), available under the zlib License, in `src/3rdparty/recastnavigation`. Attributions for the example assets can be found in [examples/ATTRIBUTION.md](examples/ATTRIBUTION.md).
