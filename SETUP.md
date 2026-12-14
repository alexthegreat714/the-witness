# The Witness for Unreal Engine

Install Git LFS before cloning. Run these commands in the checkout if any assets are still pointer files.

~~~powershell
git lfs install --local
git lfs pull
git lfs fsck
~~~

Open **Unreal/Witness.uproject** with Unreal Engine 5.9 and the Windows C++ toolchain. The playable map is **/Game/FirstCatch/Kinneret**. Build the WitnessEditor target when prompted. The compiled editor, SDK, derived data, local saves and user credentials stay on the workstation. The Android file server token was cleared in this snapshot.

The saved map and the fitted character meshes are included. Rebuilding from original art is optional. Use Python to run **Tools/faces_source.py** to restore and verify the large upstream source archive. For TreeGen authoring, run **npm ci** from each of **ArtSource/TreeGen/Studio** and **ArtSource/TreeGen/Studio29**. Keep the attribution files and read REFERENCES.md before sharing assets.

Open **Captures/Market-Performances.html** locally for the latest film and character comparisons. Older captures are local archives. The streaming host and Argus launcher run separately. Some development scripts refer to local workstation paths. Adjust them before running custom captures or rebuilding assets.

## Optional spoken names

Mission dialogue and ambient sound are included. The 96 Windows speech samples for the name picker stay local. The game skips the spoken greeting when those files are absent.

To generate the samples for local testing, install pywin32 on Windows, run `python Tools/banks_voice.py` from the repository root and run `Tools/banks_mix.py` with the Unreal Editor Python plugin in the Witness project. This imports the calls and saves the Kinneret map with its ambient audio. The full spoken-name checks in `Tools/banks_verify.py` and `Tools/test_jordan_game.py` expect those samples.
