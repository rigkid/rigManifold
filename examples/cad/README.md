# cad

![preview](img/preview.png)

Lightweight CAD on **rigManifold**: `rig.cad.box` minus `rig.cad.cylinder`, baked to an n-gon `CMesh` and presented by **rigRender3D**. Default is author chrome (**rigImGui** Scene / Properties / Log). The 3D bed is the empty central dock. Edit stock / cutter / part in Properties — CSG rebakes when you release the slider, not while dragging.

Thin kernel smoke stays in [`../csg`](../csg) (pack README screenshot). This app exercises `bakeToMesh` over CAD PODs.

Raspberry Pi is the floor. Bake stays off the hot path except when CAD data changes.

```bash
cmake -S packs/rigManifold/examples/cad -B packs/rigManifold/examples/cad/build
cmake --build packs/rigManifold/examples/cad/build --target cad
./packs/rigManifold/examples/cad/build/bin/cad/cad
./packs/rigManifold/examples/cad/build/bin/cad/cad --show
./packs/rigManifold/examples/cad/build/bin/cad/cad --smoke
```

| Flag | Role |
|------|------|
| `--author` / `--edit` | Docks + Properties (default) |
| `--show` / `--install` | UI-light: auto-orbit present, no ImGui |
| `--smoke` | Bake once and exit 0, or 1 if the kernel is missing / CSG fails |

MMB orbit, Shift+MMB pan, wheel zoom (over the 3D bed). First MMB grab turns auto-orbit off so it does not fight the mouse; re-enable on the camera's `OrbitDrive` in Properties.

Depends on **rigComponent** + **rigSystems** + **rigRender3D** + **rigManifold** + **rigImGui** (author only).
