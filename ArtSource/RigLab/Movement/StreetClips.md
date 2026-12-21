# Capernaum performance library

The data used in this project was obtained from mocap.cs.cmu.edu.
The database was created with funding from NSF EIA-0196217.

The Carnegie Mellon Graphics Lab describes [the original capture and file formats](https://mocap.cs.cmu.edu/info.php).
[Bruce Hahne's 2010 BVH release notes](https://raw.githubusercontent.com/una-dinosauria/cmu-mocap/09a07f54f3bbb58797325f009282d0b2048a2871/READMEFIRST.txt)
document usage rights for the data and conversion. See the **USAGE RIGHTS**
section. Those terms govern the source motion. The adjacent MIT license
covers a separate project.

[street.json](street.json) pins all 14 source files, hashes and trims.
Run from the project root with Python, NumPy and SciPy.

    python -B Tools/street_mocap.py
    python -B Tools/test_street_mocap.py

The converter keeps original BVH files in Unreal/Saved/StreetMotion. It
removes the synthetic T pose, evaluates the hierarchy at 120 Hz and
resamples with an anti-aliasing filter to 24 Hz. Outputs include a
Tools/baked/street_clips.npz inspection file and the game-ready
Unreal/Source/Witness/StreetClipData.inl. Only the latter is needed at
runtime. The test uses the local C++ compiler through test_banks.py.

| Indices | Purpose | Direction |
| --- | --- | --- |
| 0–3 | Shift, Wait, Observe, Survey | Idle standing with different gaze directions and weight shifts |
| 4–5 | Listen, Explain | Two people captured together. Start both at the same time for a conversation with animated gestures. |
| 6 | Knead | Both hands reach the work area at about 0.5–5.1 s. |
| 7 | Slice | Bread preparation at about 1–5.6 s. |
| 8 | Exchange | Shopper extends the right hand at about 3 and 4 s. |
| 9–11 | Start, Stroll, Stride | Walk from rest, moderate and brisk walking |
| 12–13 | Left, Right | Stepping turns with negative and positive yaw respectively |

StreetClips.h provides clamped frame access and linear interpolation.
Joints are floor-relative centimetres, with forward X, right Y and up Z.
Nose and hand points are direction markers. The files contain body motion
with no individual finger or facial performance. Retarget with the
character's own limb lengths, foot support and prop contacts. Keep the
trajectory separate when a controller already positions the actor.

StreetMatcher.h provides a CPU pose search and player. Keep one FMatcher
per resident. Tick takes seconds elapsed, intent, speed in cm/s, angular
speed in radians/s and an optional preferred take. It searches walking
and turning samples using future trajectory, stance, limb positions and
velocity. It starts whole work and conversation takes at their opening
frame. Changes preserve the outgoing pose and velocity with a decaying
offset. Returned root motion accumulates since Reset. It is safe to use
the joints alone. This custom matcher runs independently of Unreal Pose
Search and has no dependency on the Game Animation Sample.
