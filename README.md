# rigManifold


![preview](examples/csg/img/preview.png)


[Manifold](https://github.com/elalish/manifold) CSG → **`CMesh`**.

## Status

With `RIGMANIFOLD_FETCH_KERNEL=ON` (default), CMake FetchContents **Manifold v3.0.1**.
Then `available()` is true and `makeCube` / `makeDifference` / `makeUnion` fill
triangle meshes. Disable the option for a pack-only stub build (`available()` false).

## Usage

```cpp
auto man = std::make_shared<rigkit::rigManifold>();
// after init:
rigkit::ecs::CMesh mesh;
man->makeCube(mesh, 2.f, 1.5f, 1.2f, true);
```

## Hero

```bash
cmake -S packs/rigManifold/examples/csg -B packs/rigManifold/examples/csg/build
cmake --build packs/rigManifold/examples/csg/build
./packs/rigManifold/examples/csg/build/bin/csg/csg --smoke
```

Shows a CSG difference solid via **rigRender3D**.

## Pi note

Heavy CSG is desktop-first until arm64 is verified — keep the pack opt-in via `app.json`.

## License

Pack MIT. Manifold is Apache-2.0 when linked.

[API/docs](https://rigkid.github.io/rigManifold/)
