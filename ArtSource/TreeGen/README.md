# The olive grove at Kinneret

The playable map uses six species made with [TreeGen Studio 2.7.0](https://github.com/SamG-Coder/ProcThreeTree/tree/c4a89c08a8805cad56feca5d6c3a622b771e0375). The local copy contains its generation library, plus Three.js 0.187.0. See [TreeGen's MIT notice](Studio/LICENSE) and the [Three.js MIT notice](Studio/node_modules/three/LICENSE).

## The Capernaum shoreline

The newer ground layer uses [TreeGen Studio 2.9.0](https://github.com/SamG-Coder/ProcThreeTree/tree/87a234ab98f070b2d4aa29878a75c88dbd152950) and the platform-independent C++ core of [Terrain3D Scatter](https://github.com/aL1-robot/terrain3d_scatter/tree/b60624846f05118a61281864aa7a19958ef50ad0). The local runtime is separate so earlier maps can still be rebuilt. See [Studio29/LICENSE](Studio29/LICENSE), [Three.js](Studio29/node_modules/three/LICENSE) and [Scatter/LICENSE](Scatter/LICENSE). Scatter contains the six unmodified headers used by the offline sampler. Their Git blob hashes were checked against the pinned commit.

The sampler grows irregular groups of plants with fewer and smaller individuals near the edge. The placement pass uses Kinneret's ground triangles and four-centimetre habitat masks to distinguish damp hollows, trampled areas, sunny soil and shelter. The main lane stays clear for at least 2.05 metres either side of its centre. The new layer consists of 2 carobs with surface roots, 5 myrtles, 18 sage-leaved rockroses, 293 common poppies, 573 yarrow clumps, 5,167 brome clumps and 810 common reed clumps. These are authored scene choices, not a historical inventory.

The four smaller species use crossed, masked planes with a varying wind phase, height and tint. The installer groups them by side of the lane into eight static meshes with shared materials. Only carob trunks and branches participate in collision. The 6,868 placements use 58 actors and 246,368 triangles before culling. The project has no runtime Godot dependency.

Run the following from the project root to reproduce the offline layer with the existing MSVC 14.44 toolchain, Windows SDK 10.0.26100, Python and Node. The first command is needed only to restore the local Studio 2.9 library.

```
python Tools/treegen_fetch.py --v29
node Tools/treegen_bake.mjs --v29
python Tools/shore_scatter.py
python Tools/shore_botany_check.py
```

In the approved editor integration run, call `shore_botany.apply()` on the open Kinneret map and save the map. The function reuses actors by label and generates assets under `/Game/FirstCatch/Understory29`. The mesh names of the eight batches incorporate a geometry digest. Rebuild the other meshes and texture packages in a clean copy when changing their source presets. Verify the installed references using `python Tools/shore_botany_check.py --installed`.

## Original planted area

The level contains nine Mediterranean olives, eight date palms, thirteen rosemary bushes, five oleanders, thirty-nine thyme patches and twenty-nine bulrush clumps. `Tools/treegen_sites.py` places trees and `Tools/treegen_understory.py` places the smaller plants. Yaw and height vary across the lane and bank. Grass, scattered wildflowers, stones, soil wear and distant terrain retain the earlier planting pass.

Each specimen uses native static meshes in `/Game/FirstCatch/TreeGen`. Two foreground olive crowns preserve the full source geometry and fork structure. Lighter grove meshes use reduced branch and leaf grids from TreeGen. Each site has a fixed detail level. Wind uses normalized height and the per-blade weights, phase and flexibility carried in extra UV channels. Bark and foliage share the same slow gust, with a faster motion at leaf tips. The masked material uses two-sided foliage shading. Only tree wood has collision.

This workflow uses a custom offline import bridge. Playing the level requires neither an external server nor the TreeGen editor plugin. The importer uses ordinary static meshes with preselected detail instead of the optional Nanite export path.

## Rebuild in a clean project copy

Start with the planted Kinneret map (including the Verge assets). Run from the game's root with Node 22.14 or newer, Python 3.12 with NumPy and Pillow, and Unreal Engine 5.9. The sources already exist locally. Run `python Tools/treegen_fetch.py` only to restore the pinned runtime. This verifies Git blob hashes and the locked npm integrity hash.

```
node Tools/treegen_bake.mjs
python Tools/treegen_sites.py
python Tools/treegen_understory.py
python Tools/treegen_eaves.py
python Tools/run_shore.py treegen_install.py
python Tools/run_shore.py finish_inspect.py
python Tools/finish_verify.py
```

The Node script writes indexed geometry, albedo with leaf coverage, tangent normals and packed occlusion/roughness maps to `Export`. Seeds and material choices are in `Export/models.json`. The eaves script lifts and bends three crowns clear of the buildings, validates the complete triangles and saves separate mesh variants. Run it after each Node export. The installer reuses packages by name. Use a clean copy of the pre-TreeGen map and asset folder for new geometry or texture variants, or give those variants unique names.

The old tree actors are hidden and their collision is off. The initial local backup is `Unreal/Saved/Kinneret-before-treegen.umap`. The original actor labels remain in the current level for reference.

## Captures

Use the same approved Argus launch procedure as the other Kinneret captures. `--clouds` repeats the previous shoreline walk. Use `--grove` to walk under the olive and turn towards the net rack. Use `Tools/finish_reel.py` with `--before 20261213-174121` for the shoreline comparison. The 384-frame grove walk has no prior equivalent and exports one video. `Tools/finish_verify.py` accepts either capture directory.
