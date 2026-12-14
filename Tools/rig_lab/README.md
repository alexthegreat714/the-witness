# MPFB finger animation

The villagers use the [MPFB2 Game Engine armature and skinning weights](https://github.com/makehumancommunity/mpfb2/tree/0bf1118c5918b60c6f86c7ad7f05fa3cf1012613/src/mpfb/data/rigs/standard) from the MakeHuman community. These are [CC0 data assets](https://github.com/makehumancommunity/mpfb2/blob/0bf1118c5918b60c6f86c7ad7f05fa3cf1012613/LICENSE.md). ArtSource/RigLab/sources.json records the revision and SHA-256 hashes. The geometry and joint landmarks come from ArtSource/Market/human.obj.

From TheWitness, run `python Tools/rig_lab/download_rig.py` to check or restore the two data files. `python Tools/rig_lab/test_hands.py` checks 30 finger bones across both hands, their mirrored responses and wrist stability.

At each pose the bake resolves the center of each joint landmark, composes the three rotations per digit about its own pivot, and blends the resulting transforms using the authored weights. Fishing, speech and rest have different curl amplitudes. The final in-game mesh plays this motion using the existing shader. No game-time IK or physical net constraints are computed.

This uses MPFB2 data directly. The Blender MCP bridge has its own [Rigify hand controls](https://github.com/makehumancommunity/mpfb-mcp) for different rigs. Its slider calibration does not apply here.

## FreeMoCap timing

The repository [Tioluwani's FreeMoCap motion analysis](https://github.com/t1oluwani/freemocap-motion-analysis/tree/ff3bfcde46a57f3d666bcaa0e2b099e38dfcab6d) supplies the video1 body trajectories. ArtSource/RigLab/Movement includes the [MIT license](../../ArtSource/RigLab/Movement/LICENSE), exact source data, and checksums. The license notice is also embedded in Sway.inl. Include the notice when distributing the game.

Run `python Tools/rig_lab/motionsource.py` to verify or restore the data, then `python Tools/rig_lab/sway.py` to regenerate a 20-second loop at 20 samples per second. The input has 529 frames of planar data. The adaptation uses three quieter intervals of the recording, fades and retimes them, then filters periodic motion. Shoulder midpoint relative to hips supplies lateral lean. The nose-to-shoulder projection supplies timing for a small forward movement because depth data is absent. The amplitudes in centimetres were chosen for the game.
