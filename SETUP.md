# The Witness · Rev 04

**To play the complete game**, [get the Windows build](https://sky.alex-blythe.com/games/witness/download/windows?rev=04). The [release notes](Design/REV-04.md) include the Windows checksum. The package contains the finished characters, compiled dialogue and both maps. It needs 64-bit Windows, DirectX 12, the Microsoft Visual C++ x64 runtime and about 7 GB free during extraction.

## Inspect the Lake source

Install Git LFS, then run these commands in a fresh location.

~~~powershell
git lfs install
git clone --branch rev-04 https://github.com/alexthegreat714/the-witness.git TheWitness-Rev04
cd TheWitness-Rev04
git lfs pull
git lfs fsck
python -B Tools/test_lake_progression.py
~~~

Start with [LakeRegion.cpp](Unreal/Source/WitnessLake/LakeRegion.cpp), [LakeOffers.cpp](Unreal/Source/WitnessLake/LakeOffers.cpp), [the dialogue sources](ArtSource/Story/) and [the town schedules](Unreal/Content/Town/). The progression check uses Python and the source files. The full cast test also needs the character assets described below.

## Build requirements and exclusions

The project targets Unreal Engine 5.9 on Windows with Visual Studio 2022, C++ game development tools and the Windows SDK. Set `UE_WITNESS` to the Unreal installation root if needed. Build WitnessEditor for **Unreal/Witness.uproject**. The default map is **/Game/LakeRegion/LakeRegion**. The earlier map is **/Game/FirstCatch/Kinneret**.

This is a source snapshot. It cannot reproduce the complete Windows build from a clean public checkout alone.

* The five assembled MetaHuman characters and common resources under `Unreal/Content/MetaHumans`, their derived town meshes and materials under `Unreal/Content/LakeRegion/People`, and raw authoring exports under `ArtSource/Villager` are omitted. Supply your own compatible, licensed characters for the Clerk, Cook, Miriam, Salter and Widow roles and their crowd variants. Missing meshes can prevent some scenes from running.
* The Inkpot plugin source, notices and compiled story asset are included. For authoring, supply the compatible inklecate compiler and runtime using [Inkpot’s setup instructions](Unreal/Plugins/Inkpot/README.md) before reimporting Ink scripts. Standalone compiler binaries are omitted.
* Host tools, personal save files, service credentials, generated editor caches and the Windows ZIP are outside source control. Use the game page for the complete Windows download.

With a complete development checkout, compile the editor first. `Tools/lake_region_package.py` cooks both maps. `Tools/test_lake_life.py` and `Tools/test_lake_chain.py` exercise isolated sessions against a packaged development executable. The [Lake guide](LAKE.md) describes their scope.

## Archived Kinneret instructions

The following setup notes and test commands describe [the rev-03 tag](https://github.com/alexthegreat714/the-witness/tree/rev-03). Use that tag to reproduce its source layout.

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
