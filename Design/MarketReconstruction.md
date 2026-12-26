# Capernaum · Market street and landing

This is a local Unreal Engine 5.9 development pass on FirstCatch/Kinneret. It covers the market and shoreline. Some of the meshes that dominate the view come from the valley and river banks. The pass makes no changes to the story, the calendar or the playable world boundary.

## In the game

Press P or F7 to open Settings. Press 1, 2 or 3, or use A and D to cycle graphics. E switches Realistic lighting independently. Backspace resumes movement. On a stream, use P. Each stream slot has its own preference. The game reads and writes graphics choices separately from story progress. High is the local default and Balanced is the streaming default.

| Control | Balanced | High | Ultra |
| --- | --- | --- | --- |
| Lumen | Software | Software | Hardware when available |
| Shadow sampling, directional | 4 × 2 | 8 × 4 | 8 × 6 |
| Nanite target edge size in pixels | 1.55 | 1 | 0.8 |
| Skin profile | Off | Half resolution | Full resolution |
| Selected tunic hems | Authored motion | Four constraint iterations | Seven iterations |
| Instanced plants in the market | 1,875 | 3,322 | 4,963 |
| Stream render scale at 1080p output | 76% | 88% | 100% |

All three presets retain virtual shadow maps and Nanite. Disabling Nanite on Balanced would draw the fallback meshes, including full resolution ground. Ultra briefly uses software lighting on launch while the renderer populates its scene, then switches to hardware tracing on supported machines. It uses the Lumen surface cache for indirect illumination and hit lighting for reflections. Unsupported devices stay on software Lumen. This is separate from the lighting art direction switch. No gameplay preset turns on path tracing.

## What changed

1. **Geometry and shadows.** Of 420 direct map mesh dependencies, 45 now use Nanite and 18 others have three levels of detail. The 11 plant meshes loaded at runtime have their own three authored levels. The two large animated water sheets receive shadows without casting them. The shadow follow-up kept the existing clipmap levels 8 through 17.
2. **Buildings.** Eleven frontages have beveled stones, varied courses, chipped caps and small surface changes from the existing rock scan. The shapes are modeled. No measured building survey or whole-building scan is implied. See [Stone and earth](MarketRelief.md).
3. **Road.** The central grid carries real relief with a maximum offset of 1.05 cm. Gravel, dirt and ruts use a stochastic offline bake. The scatter follows the surface. Shallow damp patches and wall streaks use 34 deferred decals. The main collision surfaces explicitly request a full fallback mesh to avoid the automatic simplification of the terrain.
4. **People.** The two net workers use constrained arms and finger contact tied to the moving net. Fourteen skin materials share a Burley profile. Hair response and cloth shading have changed. The Chaos solver moves a small pinned panel on selected residents, not every garment. The five Epic character inputs remain staged separately. No MetaHuman replacement is active. See [Character pass](CastDetail.md).
5. **Plants.** Species include brome, sage, plantain, poppy, thistle, dock, sedge, yarrow, hyssop, wild oat and straw. Eleven hierarchical instanced components replace the four previously baked market beds at runtime. The counts are nested so changing quality preserves the location of surviving plants. Render distance, wind distance and shadow casting vary by height and preset. Decorative tufts are excluded from the ray tracing scene.
6. **Lake.** Six wave components drive the moving shallow-water light. Sun direction offsets the pattern at depth. Its intensity fades with depth and disappears at night. The lake uses material-based caustics. Reflections are controlled by the Lumen preset.
7. **Evidence.** The before and after stills use matching positions, timing, field of view and game inputs from the same playable scene. Time and NPC activity continue in the separate performance run. The video uses 24 fixed simulation steps per second with no generated frames or added sound. It is unsuitable for estimating FPS. The performance run uses native 1920 × 1080, uncapped, with a 120-frame sample per view per preset and no screenshot writes inside the sample windows.

## Shadow follow-up · 20 December 2026

The earlier geometry pass skipped small triangle counts. In this map a single component with only 362 triangles represents masts across 174 metres. Its broad bounds can overlap many shadow pages at once. The renderer logs its first overflow and handles excess work inline. A single warning is insufficient to tell how many frames were affected.

The follow-up moved 18 rigid groups into Nanite, including the orchard, lake bed, roof and wall sections, household objects and moored boats. Eight more base materials have Nanite support. All 18 fallback meshes retained their source triangle counts. The moving skiff, nets, sails and wind-driven plants keep their existing render paths.

| Instrumented run | Frames with a marking queue overflow | Recorded frames |
| --- | ---: | ---: |
| Earlier meshes in a separate project | 106 | 329 |
| Updated meshes, same positions and settings | 0 | 329 |
| Three presets in four locations | 0 | 2,523 |
| Streaming mode at three internal scales | 0 | 368 |

The matched route used Ultra at 1080p. The mean count of conventional instances drawn by the shadow pass fell from 775.2 to 460.8 per frame. This counter includes work across shadow views. The optional overlap report still lists large animated surfaces, which can have wide bounds even when the queue stays within capacity. The result applies to the tested routes. Night, storms and every camera position across Galilee have not been profiled.

In a separate run with shadow diagnostics off, mean FPS across the four views ranged from 38.8 to 42.3 on Balanced, 38.3 to 51.2 on High and 42.1 to 44.7 on Ultra. These are short samples with moving characters and changing CPU load. They establish no consistent frame rate gain. The 60 FPS target remains open.

The updated evidence lives in `Captures/Reconstruction/Shadows`. The original video, viewer and timing table below show the preceding build.

## Original reconstruction results · 20 December 2026

The local editor game session ran on the RTX 3090 with an eight-core limit. Each cell shows mean frames per second and the 95th percentile frame time in milliseconds. The latter measures slow frames. A steady 60 FPS needs a frame about every 16.7 ms.

| View | Balanced | High | Ultra |
| --- | --- | --- | --- |
| Street approach | 41.9 / 33.93 | 46.5 / 30.63 | 38.5 / 33.12 |
| Market stall | 46.8 / 29.81 | 29.0 / 60.27 | 39.9 / 44.66 |
| Shoreline | 42.8 / 37.36 | 31.0 / 47.92 | 40.1 / 40.83 |
| Net worker | 44.9 / 33.93 | 33.4 / 43.71 | 40.9 / 37.92 |

The run covered 1,440 timed frames. Balanced had the highest minimum across the four view averages. No view sustained 60 FPS. Median render-thread time exceeded median GPU time in all 12 samples. High had unusually slow frames during this run. Since simulation continues and the tests ran in sequence, a single pass cannot establish that Ultra is faster than High. For the next comparison, alternate preset order and profile render-thread work in the packaged client before reducing image resolution.

### Verification and limits

- The Windows Development executable and editor module built. The menu test checked preset swaps, plant counts, the lighting switch and a saved test preference. The street test covered movement, speaking to a resident, journal access and the existing five heads. Epic authentication expired before the new heads could be rigged and assembled.
- The hand test covered 1,536 grip samples. The largest modeled wrist bend dropped from about 66° to 7.4°. This is a geometry test of the two workers. Other gestures and object contacts require separate checks.
- The original gameplay capture, stills and timing run each logged the first non-Nanite shadow marking queue overflow on startup. Later measurements revealed repeated overflows. A more aggressive reduction of shadow coverage removed the warning but left visible blocks on faces. That approach was discarded.
- The isolated stream check followed Balanced, High, Ultra and Balanced again at 76%, 88%, 100% and 76% render resolution. The stream target is capped at 60 FPS. Live network delay and encoder cost remain unmeasured.
- The review contains six silent three-second gameplay shots and four interactive comparisons. The 1920 × 1080 H.264 video decoded through all 432 frames. Offline Chromium checks at widths of 1360 and 390 pixels exercised video playback, chapter seeking, all eight comparison images, slider controls and the timing table.

The capture bundle is in `Captures/Reconstruction`. Open `Capernaum.html` for the self-contained review or `Capernaum.mp4` for the recording. `Frame-times.csv` gives the CPU and GPU figures. The separate path-traced market still is an offline material and shadow study.

## Reproduce

Back up the Unreal project before regenerating art. Close the editor before replacing assets. Use the market and character recipes linked above before the final geometry pass. After changes to materials or geometry, run the Nanite flag step again. A commandlet that only enables Nanite on a mesh can leave the base material missing its Nanite shader permutation.

~~~powershell
python -B Tools/run_shore.py lake_light_install.py
python -B Tools/run_shore.py market_thickets_install.py
python -B Tools/run_shore.py render_inventory.py
python -B Tools/run_shore.py market_geometry.py
python -B Tools/run_shore.py render_inventory.py
python -B Tools/run_shore.py nanite_materials.py
python -B Tools/compile_game.py
python -B Tools/compile_game.py --game
python -B Tools/test_market_thickets.py --installed
python -B Tools/test_lane_rebuild.py --installed
python -B Tools/test_lane_motion.py
python -B Tools/test_net_grip.py
python -B Tools/test_cast_surfaces.py
python -B Tools/test_lake_light.py
python -B Tools/display_trial.py --headless
python -B Tools/test_street_game.py --ask --check-head-fallback
~~~

For rendered tests use the local Argus gateway. The command inside the gateway is `python -B Tools/display_trial.py --play`. Supply `--match` for the nine fixed views, `--movie` for the six-shot film, `--stream-check` for the isolated streaming preset check or `--reference` for the optional path-tracing study. Use `--shadow-report` to identify expensive shadow casters. This diagnostic intentionally logs overlap warnings. A queue overflow is a separate warning.

The stream check exercises the game’s stream mode and console values without connecting a browser or a signaling server. Measurements exclude the encoder, WebRTC transport and the phone. The Windows development build does not repack the published installer.

The shadow regression uses the same gateway with `--match --shadow-report` to inspect both overlap and overflow. Append `--before-casters` to replay the saved original meshes in a temporary project using the local pre-conversion inventory. Run the default test and the stream check with `--shadow-frames` to collect the overflow flag in each mode. Keep diagnostic runs separate from FPS comparisons. `Tools/test_shadow_frames.py` accepts the four session folders in control, current, preset, stream order and an output folder. It checks the actual per-frame flag, loaded materials and active Nanite groups before exporting the evidence.
