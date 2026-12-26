# The fisherman’s son • Dialogue performance

[Market close-ups](../Captures/Fisher-Voices/The-Witness-Market-Closeups.mp4) · [Five missions](../Captures/Fisher-Voices/Five-missions.mp3)

The cast uses temporary English Kokoro voices. The game loads cooked sound waves, so it needs no speech service. Use V to replay a marked line. Taking an action can interrupt a line. Offscreen lines still play and some encounters still use text.

## Changing delivery

Edit the delivery groups in Tools/directed_cast.py. Pace, pitch contour, gain, brow position and mouth corners vary by cue. The local speech model predicts phone lengths. Tools/voice_curves.py combines those lengths with the loudness of the recording to drive the jaw, lip rounding, mouth corners, brows and head accents. The generated curves run at 60 Hz. Each speaker has a separate time range in a shared conversation.

In Unreal, Performance.inl follows the sound component's playback clock with a simulation time fallback. The five market models also have eye movement and beard or hair offsets. Residents use a simpler face setup. This is procedural animation. For a recorded replacement, supply timings for that recording before rebuilding the curves.

## Residents at the stalls and landing

The resident who sells produce should glance down toward the tray between customers. Approach on foot, back away, then ride past. Look for a single glance followed by a return to work. Staying at the stall should not make the whole row stare. Joining an encounter takes priority over looking at a passerby. The glance uses distance, facing and availability. It does not test for intervening walls.

The seven base residents share arm, hand and sleeve motion. Only the baker's runner uses the separate parcel grip and its matching tunic. Check the empty hands of the young listener beside the tree as well as the runner's hands when changing either one. Leave hauling and net work on their task poses.

Each resident shifts weight through the hips and ribs with both feet planted. Walking eases this out. The free elbow folds as the lead arm comes forward. At the counter, Hannah looks between the platter, jug and olives. A visitor can interrupt with a brief look up, followed by a brow lift and a subtler change at the mouth. A glance down at the produce should never trigger this greeting.

Each of the seven resident heads and five market portraits has its own neutral pupil fit. The fit projects through the visible eyelids and keeps separate rotation centers for the two eyes. The neutral test measures the mesh in millimeters. Review oblique gaze, blinks, shading and the return to work in motion as well. The two bent workers have a tapered neck base so the edge of the source shoulder mesh stays tucked inside the tunic.

To refresh the current Kinneret wardrobe from existing local cast data, run these steps from the game folder after compiling the editor module. The import updates local Unreal assets.

```powershell
python -B Tools/villagers.py --wardrobe
python -B Tools/people_maps.py --cloth-only
python -B Tools/portrait_mesh.py
python -B Tools/face_detail.py
python -B Tools/eye_aperture.py
python -B Tools/test_resident_likeness.py
python -B Tools/test_resident_stance.py
python -B Tools/test_resident_actions.py
python -B Tools/test_counterarm.py
python -B Tools/test_merchant_gestures.py
python -B Tools/test_passing_look.py
python -B Tools/resident_joint_test.py
python -B Tools/cast_life_test.py
python -B Tools/run_shore.py wardrobe_install.py
python -B Tools/run_shore.py gaze_install.py
python -B Tools/test_street_game.py
python -B Tools/test_street_game.py --join
```

For a visual review, use the approved capture runner with `Tools/tailor_reel.py --play --film --hd`. Export with `python -B Tools/tailor_movie.py Captures/<take> <destination>`. The six camera takes use fixed steps at 24 fps and an offline ambience mix. They show the game models in motion and do not measure frame rate on a player's PC.

## Local rebuild

Run from the game folder with the existing VoiceEnv, local Kokoro files and MPFB sources. The speech pipeline checks the script against ArtSource/FisherVoice/cast.json before promoting audio. Review script changes separately when adding or removing lines.

```powershell
Unreal\Saved\VoiceEnv\Scripts\python.exe Tools\fisher_voice.py
python Tools\run_shore.py fisher_voice_install.py
python Tools\face_bake.py
python Tools\run_shore.py face_install.py
python Tools\module_link.py
python Tools\test_roads_game.py --night --full --clerk --pentecost --retry --voice
python Tools\fisher_reel.py --audio-only
```

Skip both face asset steps for audio-only changes. The face installer updates materials but reuses existing mesh packages. For geometry revisions, version the mesh suffix in both face_install.py and Performance.inl together. Keep eight UV channels and vertex color intact.

## Market hands and expression pass

The five market actors use the original forearm topology. Each side has three additional poses baked from MPFB finger bones. The native solver mixes these poses for invitations, offers, counting, pointing and refusals. On the residents, mesh sections have different parameter layouts. Their shared pose occupies primitive data slots 17–35, with forward lean, lateral shift, rib turn and roll in 32–35. Merchant hands have their own controls in 17–19. Blink and gaze timing use independent seeded clocks.

Run `python Tools/cast_life.py` after baking the market. Then run `python Tools/cast_life_test.py` to check wrist seams, pose blending, triangle areas and custom shader syntax with the Windows SDK. The seven-pass Unreal installer calls `cast_life.install()` after the original performance bank has been installed. This refreshes cast materials and adds ten new meshes. Recompile the native module for the new hand controls. A preview should log `FINGER_RIG active=10/10`. Look for the clerk bending three fingers when he counts and Miriam indicating the counter with an extended index finger.

## Recording the market

Use the authorized Argus desktop launcher for Tools/capture_witness.py with `--market --reel --dialogue --play`. The deterministic route changes an offer, listens and accepts a deal. Run `python Tools/dialogue_cut.py TIMESTAMP` with the name of the resulting Captures subfolder. It checks all 661 frame indices, finds the seven audio starts in the Unreal log, and mixes the matching game recordings with ambient loops at 24 frames per second. The movie's soundtrack is assembled offline. The separate headless test exercises Unreal's mixer and save system.
