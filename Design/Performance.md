# The fisherman’s son • Dialogue performance

[Watch the market in Unreal](../Captures/The-Witness-Market-Performances.mp4)

The cast uses temporary English Kokoro voices. The game loads cooked sound waves, so it needs no speech service. Use V to replay a marked line. Taking an action can interrupt a line. Offscreen lines still play and some encounters still use text.

## Changing delivery

Edit the delivery groups in Tools/directed_cast.py. Pace, pitch contour, gain, brow position and mouth corners vary by cue. The local speech model predicts phone lengths. Tools/voice_curves.py combines those lengths with the loudness of the recording to drive the jaw, lip rounding, mouth corners, brows and head accents. The generated curves run at 60 Hz. Each speaker has a separate time range in a shared conversation.

In Unreal, Performance.inl follows the sound component's playback clock with a simulation time fallback. The five market models also have eye movement and beard or hair offsets. Residents use a simpler face setup. This is procedural animation. For a recorded replacement, supply timings for that recording before rebuilding the curves.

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

The five market actors use the original forearm topology. Each side has three additional poses baked from MPFB finger bones. The native solver mixes these poses for invitations, offers, counting, pointing and refusals. Facial parameters occupy primitive data slots 0–9, footfalls use 10–16 and hand poses use 17–19. The merchant iris meshes move with fast gaze changes before the head catches up. Blink and gaze timing use independent seeded clocks. The other residents retain their original iris setup.

Run `python Tools/cast_life.py` after baking the market. Then run `python Tools/cast_life_test.py` to check wrist seams, pose blending, triangle areas and custom shader syntax with the Windows SDK. The seven-pass Unreal installer calls `cast_life.install()` after the original performance bank has been installed. This refreshes cast materials and adds ten new meshes. Recompile the native module for the new hand controls. A preview should log `FINGER_RIG active=10/10`. Look for the clerk bending three fingers when he counts and Miriam indicating the counter with an extended index finger.

## Recording the market

Use the authorized Argus desktop launcher for Tools/capture_witness.py with `--market --reel --dialogue --play`. The deterministic route changes an offer, listens and accepts a deal. Run `python Tools/dialogue_cut.py TIMESTAMP` with the name of the resulting Captures subfolder. It checks all 661 frame indices, finds the seven audio starts in the Unreal log, and mixes the matching game recordings with ambient loops at 24 frames per second. The movie's soundtrack is assembled offline. The separate headless test exercises Unreal's mixer and save system.
