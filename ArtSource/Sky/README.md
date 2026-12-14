# Morning sky over Kinneret

The visual reference is [Lovis Odin's moving cumulus study](https://x.com/OdinLovis/status/2131833287379398799) and its [Cloud Lab notes](https://github.com/lovisdotio/cloud-lab). The study shows a cloud under changing illumination. The lake uses its own 3D fields and shader, with the existing morning sun and a fixed time of day. No third-party code, voxels, screenshots, or video are bundled into the level.

## How it works

* `Tools/cloud_field.py` blends ellipsoids, smaller domes and several scales of noise into three density fields. The lower boundary softens around a condensation height. The 128 slices of each channel fit into a 16 × 8 grid with a half-texel margin at sample time.
* `Tools/cumulus.hlsl` runs inside Unreal's volume material. It locates each ray sample in one of the cloud banks, accounts for horizontal wind and altitude, warps the sample in three dimensions and interpolates the atlas across two adjacent slices. The banks sit along the X axis on both sides of the lake. Gaps leave open sky above the landing.
* `Tools/clouds.py` installs a single VolumetricCloud actor in FirstCatch/Kinneret. The renderer integrates the density, sunlight, sky contribution and shadows. The output uses extinction per metre. Wind and erosion are procedural. There is no weather forecast, simulation of moisture transport or rain.
* The 5.9 volume material needs **Used with Volumetric Cloud** enabled. Keep that property on the parent material. Real-time sky capture may otherwise attempt to read an unrendered cloud buffer.
* The project uses `r.VolumetricRenderTarget.Mode=1` for half-resolution cloud tracing. For slower hardware, mode 0 traces at quarter resolution with temporal reconstruction. The recorded route is fixed-step, so its playback speed does not measure live frame rate.

## Tuning

Under `/Game/FirstCatch/Sky/Surfaces/M_Cumulus`, use WindMetresPerSecond for horizontal transport, OpticalDensity for opacity and EdgeTurbulence for the amount of local displacement. The first controls the movement of whole clouds. Setting wind to zero still allows billows to evolve. The lake surface and boat have separate wave parameters.

## Rebuilding

The editor can use the saved assets without the Python dependencies. To reproduce from a copy with the lake built, run these commands in the project root.

```
python Tools/cloud_field.py
python Tools/run_shore.py clouds.py
python Tools/cloud_verify.py
python Tools/lake_verify.py
python Tools/capture_witness.py --clouds
```

The field generator uses NumPy, SciPy and Pillow. The existing atlas is reused on subsequent material builds. If you change the source image, reimport Cumulus in the Unreal Content Browser before rebuilding the material. The first level bake stores a backup in Unreal/Saved. The commandlet uses the memory cache if Zen is offline. Check the log for GALILEE OK Cumulus and a successful Python execution, then run the checks.

The last command tests the input plan only. A desktop gateway run with `--clouds --play` uses the first-person controller, hides hints, walks down to the boats, holds still and pans past the mast. Add `--inline-shaders` if worker processes stall on startup. Check the first and last frames, run `python Tools/check_frames.py --encode` on the most recent complete recording, then run `python Tools/cloud_verify.py --video Captures/<timestamp>` to check the engine log, lateral drift against a stationary ridge and the video decode.
