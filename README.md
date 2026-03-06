# GRCT

Grid Region Connectivity Test (GRCT) provides a C++14 implementation for 8-neighborhood grid connectivity clustering.

## Features

- Build cluster IDs from a grid with a valid value range `[minZ, maxZ]`
- Fast O(1) connectivity query between two cells using cluster IDs
- GoogleTest unit tests, including a colorized visualization test

## Project Layout

```text
.
├── CMakeLists.txt
├── include/
│   └── grct/
│       └── grid_connectivity.h
├── src/
│   └── grid_connectivity.cpp
├── tests/
│   ├── CMakeLists.txt
│   └── grid_connectivity_test.cpp
└── third_party/
    └── googletest/   (git submodule)
```

## Clone

```bash
git clone --recurse-submodules <your-repo-url>
```

If already cloned without submodules:

```bash
git submodule update --init --recursive
```

## Build and Test

```bash
cmake -S . -B build
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
```

## Run Visualization Test

```bash
build/Debug/grid_connectivity_tests.exe --gtest_filter=GridConnectivityVisualizationTest.PrintInputAndClusterResultForManualValidation
```

## Public API

- `GRCT::BuildClusterMap(...)`
- `GRCT::IsConnected(...)`
- `GRCT::ClusterResult`

## Notes

- This project currently does not include a LICENSE file.
- Add a LICENSE before publishing for broad public reuse.
