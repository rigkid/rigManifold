# cad

![preview](img/preview.png)

Box modeler on **rigManifold**: a kids bed in meters (Y-up), baked to n-gon `CMesh` and presented by **rigRender3D**. **1 / 2 / 3** (or **Tab**) is object / vertex / face select. Click a part (or a face / vert), then W / E / R to move / rotate / scale. **cad > Add Cube** (or Cylinder / Sphere) drops another solid. Default is author chrome (**rigImGui** Scene / Properties / Log). The 3D bed is the empty central dock.

Thin kernel smoke stays in [`../csg`](../csg) (pack README screenshot). This app exercises `bakeToMesh` over CAD PODs.

Raspberry Pi is the floor. Bake stays off the hot path except when CAD data changes. Scale folds into `CCadCuboid` size on gizmo release.

```bash
cmake -S packs/rigManifold/examples/cad -B packs/rigManifold/examples/cad/build
cmake --build packs/rigManifold/examples/cad/build --target example-cad
./packs/rigManifold/examples/cad/build/bin/example-cad
./packs/rigManifold/examples/cad/build/bin/example-cad --show
./packs/rigManifold/examples/cad/build/bin/example-cad --smoke
```

| Flag | Role |
|------|------|
| `--author` / `--edit` | Docks + Properties (default) |
| `--show` / `--install` | UI-light: auto-orbit present, no ImGui |
| `--smoke` | Bake once and exit 0, or 1 if the kernel is missing / bake fails |

MMB or Alt+LMB orbit, Shift+MMB pan, wheel zoom, F frame (over the 3D bed). First orbit grab turns auto-orbit off so it does not fight the mouse.

| Edit | Action |
|------|--------|
| Click | Select a solid (or a face / vertex in that mode) |
| 1 / 2 / 3 / Tab | Object / Vertex / Face (Tab cycles) |
| W / E / R / V | Move / Rotate / Scale / Select |
| cad > Add Cube | New box (also Cylinder, Sphere) |
| Del / Backspace | Delete the selected solid (or a camera entity) |
| Ctrl+Z / Ctrl+Y | Undo / redo (Ctrl+Shift+Z also redo) |
| View > Camera | New Top / Left / Right / Bottom window (`rigkit::openOrthoView`; MMB pan, wheel zoom, Fit) |

Depends on **rigComponent** + **rigSystems** + **rigRender3D** + **rigManifold** + **rigImGui** (author only). Ortho windows are pack chrome (`OrthoViewWindow`), not cad-local.
