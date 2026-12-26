# The Witness • The Lake

## Starting the game

Extract the whole Windows folder. Open Witness.exe. **Begin** starts A Good Night’s Catch
as the fisherman's son. **Continue** uses the last Lake checkpoint. Choose
**Rev 03 – Kinneret** for the earlier campaign and its separate saves. That
version still contains the Pharisee's student, auxiliary recruit and original
recordings. Beginning again in the Lake campaign can replace your Lake save.

This is a local Windows development build. Use a DirectX 12 graphics card and
the Microsoft Visual C++ x64 runtime. Keep the Engine and Witness folders
beside the launcher.

## Playing

* Walk with WASD. Look with the mouse. Hold Shift to run, Alt to walk slowly
  or Ctrl or U to crouch. Use E to interact and the numbered choices to reply.
* V switches between shoulder and first person. The camera pulls in near walls.
  Some scenes control your view. In town you can leave ordinary conversations
  by walking away. Story scenes can require you to finish a choice.
* J opens the notebook. A and D turn the pages. Check your work, the biblical
  hour and reference, Health, Strength and Intelligence. Look toward the sun
  in daylight for the hour. Press 7 in the notebook to change the lighting.
* M opens the map. Z changes the scale. W and S scroll. Unvisited ground is
  covered. Main leads are red, other work blue. Food is green and study purple.
  Map and journal both pause time.
* After the opening missions, go to the sleeping mat at home. Press E, then
  choose when to wake. The notebook cannot skip time. Approach the donkey
  near home and press R to ride. Press R again with room to step down.
* Eat in town, work or study. Try the reading spot during daylight. On the
  Sabbath, look for the communal reading. The week continues after sunset.

## What carries forward

The Lake story reaches The Harvest Is Past in Act 2. It keeps choices,
family outcomes, money, daily activity, map discoveries and checkpoint
position. The Lake save is witness.json under Saved/SaveGames. Checkpoints
resume at story boundaries. A mid-scene animation is not a checkpoint.
The two campaigns have different people, dialogue and story state. No
automatic conversion of old saves is attempted.

The lake uses the previous production's character assets and animation clips,
TreeGen plants, clouds and water ambience. The principal cast has eye and
mouth motion timed to text. Expect repeated crowd bodies and some clothing
intersections. The earlier recorded lines do not match the new dialogue.
Lake dialogue uses subtitles.

## Project and evidence

* Unreal/Source/WitnessLake contains the game, LakeView.inl the camera and
  set dressing, LakeStory.cpp the save logic and Townsfolk.cpp the schedules.
* ArtSource/Story contains the Ink sources. The playable package uses the
  compiled story in Unreal/Content. Kinneret stays under Unreal/Source/Witness.
* Tools/lake_region_package.py cooks both maps. Tools/stage_primary.py
  refreshes native game code in an existing private development stage.
  Tools/pack_lake.py builds and verifies a local archive from that stage.
* Tools/test_lake_chain.py launches successive missions with a copy of the
  previous checkpoint. Tools/test_lake_life.py tests the mat, study, food
  and walk-away. Both use isolated folders in Unreal/Saved/Lake.
  Automated travel puts the player near the next offer. These checks do
  not measure ordinary traversal, frame rate or every choice.
* Tools/lake_reel.py records scripted Unreal play in a private user directory.
  Fixed-step frames are encoded to 24 fps. This is demonstration footage.

Street motion data was obtained from mocap.cs.cmu.edu. The database was
created with funding from NSF EIA-0196217. Carnegie Mellon Graphics Lab.
BVH conversion by Bruce Hahne. See NOTICES.txt in the Windows folder.
