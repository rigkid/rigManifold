# rigManifold


![preview](examples/csg/img/preview.png)


[Manifold](https://github.com/elalish/manifold) CSG to **`CMesh`**.

## Status

With `RIGMANIFOLD_FETCH_KERNEL=ON` (default), CMake FetchContents **Manifold v3.0.1**.
Then `available()` is true and `makeCube` / `makeCylinder` / `makeSphere` /
`makeDifference` / `makeUnion` / `makeIntersection` fill meshes. CSG output
gets n-gon `loops` via `meshFinishFaces` (a cube is six quads). Disable the
option for a pack-only stub build (`available()` false).

`bakeToMesh` walks `CCadCuboid` / `CCadCylinder` / `CCadSphere` / `CCadBoolean`
(Contract `rig.cad.*`). Extrude, revolve, and fillet/chamfer stay authored
data - this kernel does not evaluate them.

## Usage

```cpp
auto man = std::make_shared<rigkit::rigManifold>();
// after init:
rigkit::ecs::CMesh mesh;
man->makeCube(mesh, 2.f, 1.5f, 1.2f, true);
```

## Pi

Raspberry Pi is the floor. Bake in Setup (or on edit), not every frame.
`bakeToMesh` over CAD PODs: [`examples/cad`](examples/cad) (`--smoke` /
`--show` / author). Pack hero below still exercises the kernel helpers.

## Hero

```bash
cmake -S packs/rigManifold/examples/csg -B packs/rigManifold/examples/csg/build
cmake --build packs/rigManifold/examples/csg/build
./packs/rigManifold/examples/csg/build/bin/csg/csg --smoke
```

Shows a CSG difference solid via **rigRender3D**. CAD author chrome:

```bash
cmake -S packs/rigManifold/examples/cad -B packs/rigManifold/examples/cad/build
cmake --build packs/rigManifold/examples/cad/build --target cad
./packs/rigManifold/examples/cad/build/bin/cad/cad --smoke
```

## License

Pack MIT. Manifold is Apache-2.0 when linked.

## Style

Format first-party `src/` and `examples/` with clang-format before commit (never `third_party/`).

```bash
./tools/format.sh
./tools/install-hooks.sh    # once per clone - pre-commit formats staged C/C++
```

Hooks only look for `clang-format` on PATH and warn, without formatting, when it is missing. Put it on PATH:

- **Windows:** install [LLVM](https://github.com/llvm/llvm-project/releases) (enable "Add LLVM to the system PATH"), or `winget install LLVM.LLVM`, then open a new shell. Confirm: `clang-format --version`.
- **macOS:** `brew install clang-format`
- **Linux:** `sudo apt install clang-format`

From a RigKit host checkout, `tools\install-hooks.bat` / `./tools/install-hooks.sh` wires every pack repo. Full policy: [RigKit packs Style](https://github.com/rigkid/RigKit/blob/main/packs/README.md#style).

[API/docs](https://rigkid.github.io/rigManifold/)
