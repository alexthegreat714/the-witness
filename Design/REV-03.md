# The Witness · Rev 03 · At the Water’s Edge

[Watch the update](https://alex-blythe.com/games/witness/#rev-03) · [Compare four views](https://alex-blythe.com/games/witness/#rev3-compare) · [Windows alpha](https://sky.alex-blythe.com/games/witness/download/windows?rev=03) · [Source at rev-03](https://github.com/alexthegreat714/the-witness/tree/rev-03) · [Previous revision](REV-02.md)

Start at the market in Capernaum, pass the stalls and walk down to the fishing boats. Watch a buyer leave the table, then look at the hands pulling the net out of the water. These few steps cover the biggest changes since *The Road Home*.

Rev 03 concentrates on movement, contact with objects and the appearance of the market and landing in Unreal Engine 5.9. The three playable beginnings, mission decisions, weekly calendar and current map boundary carry forward. Graphics preferences are stored separately from story progress.

## Watch the changes

| Recording | Where to look |
| --- | --- |
| [From the market to the lake](../Captures/Rev03/rev-03-landing.mp4) · 18 s | Six views from the lane to the water. At 0:15, follow the strand between the upper thumb and index finger. |
| [How a turn begins](../Captures/Rev03/rev-03-turns.mp4) · 12.5 s | Earlier and revised versions of the same encounter. Follow the gray-haired worker’s feet. The turn repeats at half speed. |
| [Back to work](../Captures/Rev03/rev-03-rack.mp4) · 6.5 s | The full frame shows how long each worker stays at the rack and which way each leaves. |

All three clips are silent Unreal captures at 1920 × 1080, presented at 24 frames per second. The six-shot film records the market reconstruction before the final shadow and turning work. The two clips at the rack cover the later movement changes. The comparison viewer on the website pairs earlier and updated captures of the fisherman, stall, merchant and shoreline. The recordings illustrate movement and appearance. The performance figures below come from a separate run.

## The people at the landing

### A turn has a beginning and an end

Small changes of direction can stop at the eyes and head. For a larger change, the shoulders follow, weight shifts to one leg, then the free foot moves. Residents divide a half-turn into several steps. Individual timing and a short settling movement break up the old constant rotation. At the rack the workers have separate departure times. Buyers leave from the pose they held at the stall, which reduces visible jumps at the end of a sale.

Compatible characters use captured left and right turns. Characters holding equipment retain their task poses. The movement tests exercised 64 residents at 24, 30, 60 and 120 updates per second. The sandal and garment controls still allow some foot sliding, especially on uneven ground. The system does not solve every foot contact against the terrain.

### How the two workers hold the net

The two shore workers now share motion between the twine and the joints reaching for it. The upper hand pinches the cord, the other adjusts its grip as the load changes, and the arms keep their length through short pulls and pauses. The wrist follows the direction of the forearm. In the close-up, watch the line at the thumb as the man draws it toward his chest.

Across 1,536 sampled hand poses, the largest measured wrist bend was **7.4°**. The test checks the thumb, forefinger and strand together. It cannot rule out every instance of a finger passing through another part of the mesh.

### Skin, hair and cloth

Fourteen skin materials share a Burley subsurface profile. The mask preserves detail around the eyelids and lips. Hair highlights now follow the direction of the strands, and the linen response changes along the folds. On High and Ultra a small pinned panel on selected tunics keeps moving briefly when a resident stops. The remaining fabric follows the authored motion. This release uses the existing cast and rigs. MetaHuman replacements remain outside the playable build.

## From the houses to the shallows

- **Stonework.** Eleven house fronts have irregular stone courses, worn caps and beveled edges. The modeled stones use detail from a rock scan. Low sunlight makes the broken outline along a wall easier to see.
- **The road.** The lane surface varies in height by up to 1.05 cm from its base. A baked mix of soil, wheel ruts and gravel breaks up the repeating ground pattern. Thirty-four decals add damp areas and wall streaks. Ground scatter follows the relief. Main collision surfaces keep their full fallback meshes.
- **The verges.** Eleven instanced plant groups replace four fixed market beds. Look for brome, sage, plantain, poppy, thistle, dock, sedge, yarrow, hyssop, wild oat and straw. Plants shared between presets stay at the same coordinates. Switching to a denser setting fills the gaps. The plant meshes have three levels of detail and different wind and shadow distances.
- **The lake.** Six wave components move the light bands across the shallows. Their position follows the sun and their intensity fades with depth and at night. The water material creates this effect. Lumen handles reflections. The two large animated water surfaces receive shadows without casting them.
- **Reference lighting.** The [path-traced market study](https://alex-blythe.com/games/witness/footage/rev-03-path-tracing-study.jpg) is an offline still for comparing light and materials. Every gameplay preset uses Lumen.

## Try the graphics settings

On foot press **P** or **F7**. Select **1**, **2** or **3**, or use **A** and **D** to cycle. **E** switches Realistic lighting independently. **Backspace** closes settings. In a streamed session use **P**. [See the settings screen](https://alex-blythe.com/games/witness/footage/rev-03-ultra-settings.jpg).

| Setting | 1 · Balanced | 2 · High | 3 · Ultra |
| --- | --- | --- | --- |
| Default use | Streaming | Local play | Optional |
| Lumen | Software | Software | Hardware when supported |
| Skin profile | Off | Half resolution | Full resolution |
| Selected tunic hems | Authored | 4 constraint passes | 7 constraint passes |
| Market plants | 1,875 | 3,322 | 4,963 |
| Internal render scale for a 1080p stream | 76% | 88% | 100% |
| Directional shadow sampling | 4 × 2 | 8 × 4 | 8 × 6 |
| Nanite target edge size | 1.55 px | 1 px | 0.8 px |

All three retain virtual shadow maps and Nanite. On supported machines Ultra starts with software lighting while the scene fills, then enables hardware tracing. It uses the surface cache for indirect light and hit lighting for reflections. Unsupported machines stay on software Lumen. Turning on Realistic lighting alone does not enable hardware ray tracing.

## Shadows and performance

The old shadow queue could overflow when large groups of rigid objects entered the view. The follow-up moved 18 more groups onto Nanite, bringing the count from 27 to **45 of 420 directly referenced meshes**. A separate 18 have three conventional levels of detail. Moving boats, sails and nets retain their animation paths.

| Camera run | Frames with queue overflow | Total frames |
| --- | ---: | ---: |
| Earlier geometry | 106 | 329 |
| Same route with revised geometry | 0 | 329 |
| Additional preset sweep | 0 | 2,523 |
| Isolated stream check | 0 | 368 |

[Frame-by-frame shadow results](Rev03/Shadow-frames.csv) show where the previous queue filled. Zero overflow on these routes does not guarantee the same result everywhere in the world.

The following figures are average FPS on an RTX 3090 at native 1920 × 1080, uncapped, **before the last turning pass**. Each cell covers 120 frames with the clock and residents running. No screenshots were written inside the sample windows.

| View | Balanced | High | Ultra |
| --- | ---: | ---: | ---: |
| Lane | 40.0 | 38.3 | 44.7 |
| Market | 39.2 | 51.2 | 42.1 |
| Shore | 38.8 | 46.5 | 42.5 |
| Net close-up | 42.3 | 45.9 | 42.5 |

The [timing data](Rev03/Frame-times.csv) includes 95th-percentile frame time, GPU, game and render timings. These short runs vary with the scene. They do not establish which preset will run fastest through a whole session. **The 60 FPS target remains open.** Network delay and playback on a physical phone were outside this benchmark.

## Windows build and source

Extract the [Windows 64-bit ZIP](https://sky.alex-blythe.com/games/witness/download/windows?rev=03) into a fresh directory. Open **Start here.txt** inside **The Witness** for the controls. The download link serves the current alpha. Use the checksum below to identify this particular build.

- Rev 03 archive size is **1,338,828,484 bytes**.
- SHA-256 is `59183a25eb8fc569038b12f932098fb495e0b006b140fc0ef73d9bf1ac63b0d5`.
- The archive was checked against every staged player file. The packaged map, fonts, resident meshes, 75 street voice files, hand meshes, plant material and skin profile were checked in the game data.
- The standalone player completed an isolated walkthrough covering the journal clock, buying food, Temple study and returning from the court. The check used a fresh test save.

For a reproducible checkout, follow [SETUP.md](../SETUP.md) with Git LFS and tag **rev-03**. [Compare the source with Rev 02](https://github.com/alexthegreat714/the-witness/compare/rev-02...rev-03).
