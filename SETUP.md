# The Witness for Unreal Engine

Install Git LFS before cloning. Run these commands in the checkout if any assets are still pointer files.

~~~powershell
git lfs install --local
git lfs pull
git lfs fsck
~~~

## Reproduce Rev 03

For a new checkout with Git LFS installed, use the release tag.

~~~powershell
git clone --branch rev-03 https://github.com/alexthegreat714/the-witness.git TheWitness-Rev03
cd TheWitness-Rev03
git lfs pull
~~~

The [revision notes](Design/REV-03.md) include the archive checksum, controls and examples. The packaged game already has its resident rigs. The optional character studio and capture utilities are development tools and are unnecessary for a normal build.

## Build on Windows

Install Unreal Engine 5.9, Visual Studio 2022 with C++ game development tools, the Windows SDK and the .NET Framework SDK. If UnrealBuildTool reports that SwarmInterface cannot find NetFxSDK, check the .NET Framework SDK component in Visual Studio Installer.

Open **Unreal/Witness.uproject** with Unreal Engine 5.9. The playable map is **/Game/FirstCatch/Kinneret**. Build the WitnessEditor target when prompted. The compiled editor, SDK, derived data, local saves and user credentials stay on the workstation. The Android file server token was cleared in this snapshot.

For a command-line build, run the following from the repository root with Python installed. Set the first line to your Unreal installation. If you use a separate Unreal AutoSDK, set `UE_SDKS_ROOT` in the same shell before compiling.

~~~powershell
$env:UE_WITNESS = 'D:\Games\Epic Games\UE_5.9'
python Tools/compile_game.py
~~~

The first launch builds local mesh and audio caches. Allow extra time for that first run. The saved map and the fitted character meshes are included. Rebuilding from original art is optional. Use Python to run **Tools/faces_source.py** to restore and verify the large upstream source archive. For TreeGen authoring, run **npm ci** from each of **ArtSource/TreeGen/Studio** and **ArtSource/TreeGen/Studio29**. Keep the attribution files and read REFERENCES.md before sharing assets.

## Check the build

With the editor closed, run the following from the repository root. The test opens Kinneret without a graphics renderer, plays the five missions and checks saves, audio playback and character cues. It uses a preview save in this checkout. A first run can take several minutes.

~~~powershell
python Tools/test_roads_game.py --night --full --voice
~~~

## Rev 01 encounters

The 75 voice recordings, lip cues and imported Unreal sounds are included. No speech service is needed to play. The first two checks below use the MSVC x64 Native Tools command prompt or the AutoSDK configured above. The remaining checks use your compiled Unreal project with the renderer disabled. Close the editor and run one at a time.

~~~powershell
python Tools/test_banks.py --street
python Tools/test_street_voice.py
python Tools/test_street_game.py
python Tools/test_street_game.py --join
python Tools/test_street_game.py --ask
python Tools/test_street_game.py --leave
python Tools/test_west_street_game.py
~~~

The four net repair checks at the start of The Booth cover listening, helping, asking what happened and stepping away. The last check takes the student from the Jordan to Tiberias, asks the road crew a question and verifies the return trip and XP award. Watch the [two Rev 01 recordings](https://alex-blythe.com/games/witness/#rev-01) for the camera and HUD.

Open **Captures/Market-Performances.html** locally for earlier character comparisons. The streaming host and Argus launcher run separately. Some development scripts refer to local workstation paths. Adjust them before running custom captures or rebuilding assets.

## Optional spoken names

Mission dialogue and ambient sound are included. The 96 Windows speech samples for the name picker stay local. If a sample is absent, Unreal logs a missing `Caller_*` sound warning and skips that greeting. Only the greeting is affected.

To generate the samples for local testing, install pywin32 on Windows, run `python Tools/banks_voice.py` from the repository root and run `Tools/banks_mix.py` with the Unreal Editor Python plugin in the Witness project. This imports the calls and saves the Kinneret map with its ambient audio. The full spoken-name checks in `Tools/banks_verify.py` and `Tools/test_jordan_game.py` expect those samples.
