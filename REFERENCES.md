# Visual research • The Witness

## Shoreline, materials and sound

[Ziwen Xu's game development checklist](https://x.com/ziwenxu_/status/2132028116604178724) supplied the vocabulary for this pass. The linked text describes techniques. The meshes, masks and sound loops introduced in this pass were built locally. The stone, wood, fabric and ground shaders also reuse the project's Poly Haven inputs listed below.

| What to look for | Implementation in Kinneret | Files in Tools |
|---|---|---|
| Readable shapes in sun and shade | Lumen bounce and reflection quality, contact shadows, softened sun, volumetric haze, local exposure and film response | finish.py |
| A worn path from the stalls to the nets | Sandal impressions, height blending, wetness and roughness near water, small stones and drifting reeds | path_maps.py, finish_surfaces.py, strand_detail.py |
| A layered eastern shore | Three rings of eroded terrain, drainage and slope masks, rock projection, groves and courtyard roofs | ridge_source.py, ridge_pass.py |
| A market that explains the errand | Baskets, catches, figs, cloth and jars arranged around the same interaction points | dressing.py |
| Seven distinct villagers | Shaped cloth, woven normal maps, surface scattering on skin, shaded eyelids and per-person procedural animation | people_maps.py, people_finish.py |
| Changing ambience near boats and trees | Four independently looping mono emitters with positional falloff | landing_audio.py, landing_mix.py |

The existing project uses dynamic lighting and virtual shadow maps. The pass keeps one lighting path. There is no separate baked lightmap pass. The tunics follow the original movement channels. Skeletal interaction, cloth simulation, eye contact and dialogue animation remain future work. The ridge geometry is scenic and uses compressed distances.

## Villager pass, December 13

- [Shikhar's X post](https://x.com/xikhar/status/2131710174582960467) was inaccessible directly. [Secondary coverage](https://siagentnews.com/articles/openai-s-gpt-6-3-astra-reportedly-helps-a-creator-build-a-cyberpunk-04cab3.html) attributes the city demo to Astra, Unreal, Blender, fal and Tripo. The coverage names Tripo for the characters. This project used neither Tripo nor fal.
- An [Astra 6.3 Unreal developer on Reddit](https://www.reddit.com/r/OpenAI/comments/1yjqbw8/5th_and_final_iteration_a_little_unexpected_to/) describes a procedural locomotion experiment. The discussion flags a knee issue on stairs. We use slow playback and stationary camera holds to check for foot drift, hand placement and clipped clothing. We did not reuse their solver.
- [A Blender thread](https://www.reddit.com/r/blender/comments/1yi0ny1/question_for_blender_users/) and a [Codex game development discussion](https://www.reddit.com/r/ChatGPT/comments/1yjrfqc/am_i_reinventing_the_wheel_with_realistic_human/) point to [MPFB2](https://github.com/makehumancommunity/mpfb2). We used its shape and expression targets directly in Python, together with the [MakeHuman system pack](https://static.makehumancommunity.org/assets/assetpacks/makehuman_system_assets.html). [The project license](https://static.makehumancommunity.org/about/license.html) distinguishes core CC0 art assets from code. The downloaded inputs and checksums are in [the manifest](ArtSource/Faces/sources.json).
- [FreeMoCap](https://github.com/freemocap/freemocap) came up in [this Unreal discussion](https://www.reddit.com/r/UnrealEngine5/comments/1sdrth4/open_source_ai_motion_capture_fullbody_and_ball/). A future recording session could capture a net maker lifting, inspecting and folding a net using [calibrated cameras](https://github.com/freemocap/freemocap-docs/blob/main/docs/guides/camera-setup.mdx). The current pass uses procedural animation. No footage was supplied for motion capture.

- [An Unreal developer on Reddit](https://www.reddit.com/r/unrealengine/comments/1bhf37e) retargeted [ALS Refactored](https://github.com/Sixze/ALS-Refactored) to Manny and MetaHumans. Its foot locking and pelvis adjustments are useful references for walking down the slope to the boats. The [MIT-licensed project](https://github.com/Sixze/ALS-Refactored/blob/main/LICENSE.md) lists Unreal 5.8 on main. Our project uses 5.9 and the villagers have no skeletal rig yet. Test with one rig on a separate copy before adding it to the game. No ALS code was installed.

- The [same Codex discussion](https://www.reddit.com/r/ChatGPT/comments/1yjrfqc/am_i_reinventing_the_wheel_with_realistic_human/) also links [MakeHuman's MPFB MCP bridge](https://github.com/makehumancommunity/mpfb-mcp). This is the most useful lead for directing character work from a coding assistant in Blender. Start with one fisher, save the preset, add a Rigify rig and use the finger controls to pose a grip. Check fingertip locations against the net cord, export a copy, and test skin weights in Unreal. The bridge was researched only. This project currently reads the morph data directly.

## First Catch implementation

First Catch uses the [MPFB2 game armature and finger weights](https://github.com/makehumancommunity/mpfb2/tree/0bf1118c5918b60c6f86c7ad7f05fa3cf1012613/src/mpfb/data/rigs/standard) directly at bake time. Its extra 20-second balance loop adapts [Tioluwani's FreeMoCap analysis data](https://github.com/t1oluwani/freemocap-motion-analysis/tree/ff3bfcde46a57f3d666bcaa0e2b099e38dfcab6d) under [MIT](ArtSource/RigLab/Movement/LICENSE). Distribute this notice with builds. The recording supplies two-dimensional motion. Forward lean is synthesized, and each actor tilts slightly around planted feet. The game uses neither the MPFB MCP server nor ALS Refactored. See the [rig tests and processing notes](Tools/rig_lab/README.md).

## The four most useful leads

- [Shikhar / @xikhar](https://x.com/xikhar/status/2131710174582960467) — the combination you remembered. [Coverage of the demo](https://siagentnews.com/articles/openai-s-gpt-6-3-astra-reportedly-helps-a-creator-build-a-cyberpunk-04cab3.html) reports Astra, UE5, Blender and fal, with Tripo for character models. The claimed time is for a demo. The production cost and effort needed for a whole game are unknown.
- [@cfenghub](https://x.com/cfenghub/status/2131912233974223012) — the scenery conversation pointed to [Watershed](https://github.com/Leonxlnx/watershed). Use it to study drainage, sediment and eroded silhouettes along the hills. Its output is a landscape film. Build terrain appropriate for being inspected from a meter away.
- [@SamGCoder](https://x.com/SamGCoder/status/2131837944046739524) — [TreeGen Studio](https://github.com/SamG-Coder/ProcThreeTree). Its generation library now supplies Kinneret’s olive trees, date palms, shrubs, herbs and bulrushes. The [local source notes](ArtSource/TreeGen/README.md) document the import bridge, license and roof clearances.
- [@Haleeeemahh](https://x.com/Haleeeemahh/status/2131696547788128744) — previously associated with [Afterlight](https://browsergaming.com/games/afterlight/). Study diffuse bounce, exposure and the transition from outdoors to shade. Compare a sunlit courtyard wall to a doorway illuminated only by reflected light.

## Other examples you grouped with these

[Thomas Sottiaux](https://x.com/thsottiaux/status/2131853249791828287) · [@RezAIT00](https://x.com/RezAIT00/status/2131537596882825381) · [@TokenGremlin](https://x.com/TokenGremlin/status/2131561586829476096) · [@realfrankwilder](https://x.com/realfrankwilder/status/2131905357698252957). The last was part of the sailing-game conversation. Treat these as visual leads. I have not verified their individual production stacks.

## In-game materials

MarketDay uses the head and neck of the [MakeHuman base mesh](https://github.com/makehumancommunity/makehuman/blob/master/makehuman/data/3dobjs/base.obj) under the [core asset CC0 license](https://static.makehumancommunity.org/about/license.html). The original source file retains its credits. Bodies, clothing, motion and nets are custom geometry. The [MarketDay source manifest](ArtSource/Market/sources.json) identifies the six additional Poly Haven surfaces. The water simulates moving ripples and a shallow gravel bed in an opaque material.

The Galilee maps use [Poly Haven CC0 textures](https://polyhaven.com/license). [The source manifest](ArtSource/sources.json) links each material to its original page. The water uses the normal map of damp sand at two different scales and speeds. Timber, stone, plaster, ground and cloth combine surface scans with vertex tints. The buildings, boats, terrain, vegetation and props are generated in 3D by Tools/galilee_model.py. The illustrations remain in the separate story prototype.

## Rev 02 credits

The data used in this project was obtained from mocap.cs.cmu.edu. The database was created with funding from NSF EIA-0196217. The [Capernaum performance library](ArtSource/RigLab/Movement/StreetClips.md) lists the 14 motion clips, conversions and attribution.

The handwritten journal uses [Kalam Regular](https://github.com/google/fonts/tree/main/ofl/kalam) under the [SIL Open Font License](Unreal/Content/Lettering/Kalam-OFL.txt).

## Proposed production pass

1. Keep the 3D route short. Set one visual target from the landing, looking along the water with a fisher repairing linen mesh, a weathered hull and hills reflected in the shallows. Compare it at eye height to ChapterOne/art/shore.png.
2. Use Blender for a joinery-accurate boat, clay jars with worn rims, and three sizes of uneven basalt. Build a repeatable wall section but vary repairs, pointing and corner stones. Work at real scale. Add roughness and normal detail before adding more geometry.
3. In Unreal use physically based materials, Nanite where appropriate, Lumen, water with shoreline depth color, atmospheric perspective and a restrained exposure range. Stage one person in sun and one in shade before filling the street. Test the frame in motion, including foliage shimmer, contact shadows and eyes. Measure frame times on the actual target hardware.
4. Use Astra for editor automation, gameplay state, tests and visual comparisons. Evaluate Tripo or fal for exploratory props only after agreeing on cost and usage rights. Neither service was used in this build. Give the protagonist a custom rig, age-appropriate proportions, worn linen and a distinct gait when he carries the basket.
5. Port the journal and choices to Unreal, replace spatial labels with environmental cues, then test whether a new player can find Hannah without help. Keep the first playable scene as a comparison for the dialogue and branching logic.
