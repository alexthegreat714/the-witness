# Capernaum in motion

[Gameplay reel](../Captures/Seven-Passes.mp4) · [Interactive comparisons](../Captures/Seven-Passes.html) · [Portable review with embedded media](../Captures/Seven-Passes-Portable.html) · [Phone controls](SkyPlay.md)

The changes focus on Kinneret, the Capernaum landing, the crossing and the market in *Night Catch* and *The Booth*. Walk from the olive tree out to the boat, then return in the morning and watch the light move across the stalls. At the booth, study the two pages of Hanan’s account.

## What changed

| Pass | Visible change | How to reproduce it |
|---|---|---|
| 1. Ground cover | 6,868 plants in patches around verges, the shore and buildings. A wide walking lane stays open. | [TreeGen Studio 2.9 and Terrain3D Scatter](../ArtSource/TreeGen/README.md) produce 14 mesh variants across 58 components. The build uses Scatter’s CPU clustering code offline. |
| 2. Villagers | Five people at the market change their grip, blink, look at speakers and gesture. | The [performance system](Performance.md) uses local MPFB geometry, baked finger poses, voice curves and material parameters. See Tools/cast_life.py, MarketMotion.inl and Performance.inl. |
| 3. Homes and trades | Nine façades have shutters, reedwork, hanging textiles and roof access. Pottery, scales and writing tools distinguish stalls. | Background Blender modelling in Tools/village_pottery.py and [Sculta](https://github.com/wrong-nebula/sculta) 0.4.7 CLI in Tools/village_sculta.py produce the two geometry banks under ArtSource/Households. Tools/village_detail.py assembles seven layers with 66,696 triangles. |
| 4. Light and materials | Morning sun across masonry, worn wood and moving shade cloth. | Tools/seven_install.py sets the lighting and exposure. Tools/finish_surfaces.py and Tools/people_finish.py control the surface response. |
| 5. Lake and sky | Haze thickens and wind, cloud cover, whitecaps, lantern light and boat motion change through the squall. | Tools/cumulus.hlsl, Tools/lake_surface.py, LakeWeather.inl and Lake.inl. The [Cloud Lab](https://github.com/lovisdotio/cloud-lab) reference informed the Unreal shader. The two storm swell terms match on the boat and water. Rain is a translucent screen effect. |
| 6. Reading and touch | Serif titles, journal pages, map hatching and quieter interaction hints. The numeric keys move out of the way during travel. | LandingOverlay.inl, BanksField.inl, FisherHUD.inl, the Sky player and the staged Source Serif 4 font and license in Content/Lettering. |
| 7. Integration | Compare light, gestures and sightlines across one playable route. Skin, hair, small props, the ledger view, rain and hint timing received further changes after capture. | Tools/seven_polish.py, MarketRuntime.inl and the capture tools below. |

These passes use the local game assets. No paid fal calls or full-body capture sessions were used. The characters still have stylized hair and clothing. This work does not give every settlement or origin the same level of detail.

## Rebuild and verification

Use the game folder as the working directory. Keep a copy of Kinneret and its content before reinstalling. The local tools expect the original project’s base actors, baked assets and the UE 5.9 installation. With the asset banks in place, the main editor script installs the current versions of the full set. The smaller polish script updates only the cast and households.

```powershell
python Tools/shore_botany_check.py
python Tools/cast_life_test.py
python Tools/village_detail.py
python Tools/run_shore.py seven_install.py
python Tools/compile_game.py
python Tools/shore_botany_check.py --installed
python Tools/test_lake.py
python Tools/test_banks.py --fisher
python Tools/test_banks.py
python Tools/phone_playtest.py
python Tools/check_public_launcher.py --fullscreen
```

The story tests exercised all four convoy outcomes, 324 market histories and all eight origins. They checked 11,632 fisherman save round trips and 46,233 general campaign save round trips. Geometry checks covered 50 hand poses, and the shader test compiled 20 static HLSL blocks. The numerical water test covers the base waves and oar reach. The actual crossing was also run in Unreal.

The Windows packaging script stages the Win64 Shipping build and replaces the download after a ZIP integrity check. The staged process test checks 40 seconds of startup. It does not exercise a full Windows playthrough. For approved local rendering and streaming follow the [gateway procedure](SkyPlay.md). Keep credentials, gameplay slots, leases, diagnostics and test output out of all downloads.

## Capture record

The paired views come from two 45-frame market runs, 20261214-003032 and 20261214-093609, using the same controls. The comparison includes the first six passes. The reel combines two seventh-pass sessions with a fixed simulation step of 1/24 second. This timing specifies playback speed and cannot measure real-time frame rate. The separate mix uses four existing shoreline sounds and complete English dialogue cues timed to the cuts.

The capture script takes the options `--full --seven --play --console-editor --inline-shaders` through the approved desktop gateway. Add `--ledger` for the second run, which holds the interaction long enough to read both sides and hear the clerk. To rebuild the offline review from the recorded frames, run

```powershell
python Tools/seven_reel.py 20261214-095052 20261214-100631
python Tools/seven_review_test.py
python Tools/seven_review_test.py --portable
```

The December 14 Windows archive contains 1,163,008,345 bytes. The public download matched the verified local ZIP at the beginning, midpoint and end. Both offline review pages passed playback, seek and comparison tests at 390 × 844 and 1440 × 960. The larger portable HTML includes the video and images, so it can be moved on its own.

## Streaming measurements

The 1080p test used Chrome in a phone-sized viewport on the host with software video decoding. Five input-to-visible-frame probes took 241, 223, 208, 261 and 151 milliseconds. A shorter render queue and lower shadow detail measured 241 ms median. Disabling the one-frame thread lag and changing shadow density earlier measured 276 ms median. Both experiments were reverted. The original settings had the lowest median at 223 ms. A real cellular connection remains untested.

Unreal logged a virtual shadow map marking queue overflow during startup. It did not prevent play or the captures. Investigate which large non-Nanite meshes cast shadows before changing global shadow quality. The stream uses the host PC and requires an active playtest registration and GPU admission.
