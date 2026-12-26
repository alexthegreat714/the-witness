# The fisherman's son
## Capernaum to Arbel • AD 27

[Watch the market close-ups](Captures/Fisher-Voices/The-Witness-Market-Closeups.mp4) · [Listen to all five missions](Captures/Fisher-Voices/Five-missions.mp3)

The English scratch cast speaks during play. Press **V** when Replay appears to hear a market offer, conversation or reply again. Choices advance immediately. Launch with `-NoFisherVoice` to silence the new cast while keeping the subtitles and environmental audio.

The close-ups show the widow, the salters’ agent, the cook and the clerk responding to offers in Unreal. Their mouths, eyebrows and gaze move during play. The film uses the game’s cue times to mix the synthetic performances and ambient sound back into the capture. [How the performances work](Design/Performance.md)

The listening reel starts with Night Catch, then The Booth at 0:14, Hide Him at 0:26, Fish Baskets at 0:39 and Seizure at 0:51. The [earlier voice preview](Captures/Fisher-Voices/Capernaum-to-Arbel-VO.mp4) uses the original cast recordings and predates facial animation.

[Watch the new chapter reel](Captures/Market.html) · [Open the video](Captures/20261213-212528/Capernaum-to-Arbel.mp4)

[Watch the opening in Unreal](Captures/20261213-203838/Night-Catch.mp4) · [Open the Unreal project](Unreal/Witness.uproject) · [Western Galilee](WESTERN-GALILEE.md)

![The boat at dusk](Captures/20261213-203838/view0111.png)

You are seventeen. The boat belongs to your father Hanan. Some days it feels as though it belongs to the man at the customs booth. Tonight your brother Eleazar wants you to make a promise before you know who you are helping.

## Start

Open Witness.uproject with Unreal Engine 5.9 and press **Play**. Click the viewport. Choose **1** for the fisherman's son, then a name and a byname. Your father's name gives you *bar Hanan*. Press **Y** at the opening screen for gentler descriptions. **2** starts the Pharisee's student in Jerusalem and **3** starts the Roman auxiliary recruit in Sebaste. All three start with zero experience and learn through their actions.

A returning campaign loads automatically. To switch stories on foot, open **J**, hold **Shift** and press **R**, then choose **1**. Confirming a new name replaces the current campaign checkpoint. Keep a copy of `Unreal/Saved/Jordan-v1.txt` if you want two independent campaigns. The game retains a rolling backup, which changes with each save.

## One night on the lake

| Moment | Controls |
| --- | --- |
| At the landing | Move with WASD and look with the mouse. Follow the gold marker. Press E to speak, collect the gear and board. |
| Outside the breakwater | W rows, A and D turn, S brakes. V changes the view. Row toward open water. |
| Two good casts | Press E as the diamond enters the gold band. Alternate A and D, starting on A. Give your hands a moment to recover. |
| The squall | E drops the sail. Tap F to bail. Follow the steering cue and hold the bow steady for eight seconds. A capsize restarts the squall with both catches intact. |
| Broken timber | Press E at each prompt. Choose 1 or 2 when your father and brother disagree. |
| The watch | L puts out the lamp. Wait for the boat to pass, then press B and follow the marker to the shed. |

![The net opening beside the skiff](Captures/20261213-203838/view0222.png)

## The Booth

![Miriam and the widow at the scales](Captures/20261213-212528/view0465.png)

Approach the gold marker and press **E** to begin. Move with **WASD** and look around while bargaining. Walk away or press **Backspace** to leave. Only a completed sale changes your purse.

| Place | Controls |
| --- | --- |
| On the shore | Send small fish left with **A**, large fish right with **D**. Decide whether to return the catfish or keep it for the cook. |
| Miriam’s stall | Carry the basket to market. Use **A/D** to adjust the weights. Press **E** to check the balance. Set the asking price with **Q/F** and press **E** to post it. |
| Widow and salter | **Q** lowers your offer and **F** raises it. Watch the buyer’s response before pressing **E** to settle. You can trade a lower price for a promise of work. |
| Centurion’s cook | **E** takes the coin, **Q** trades for bread and **F** turns him down. He pays more for the catfish. |
| Customs | **E** offers the toll. Inspect the two leaves with **A** and **D**. Decide whether to invite the clerk to supper. |
| At the oven | Take bread with **A** and oil with **D**. **E** pays for what you need. Bartered bread is already packed. |

## The search and the journey

Use **E** at the marker, a number to answer, and **E** to read on. Walk away or press **Backspace** to leave. Answers already given stand. **J** shows your immediate family, accounts, reports and faction standing. **H** toggles the display.

- **Hide Him.** Go to the shed and choose a shelter. **C** toggles the porter's coat during the search. Supporting the man drains your grip as you walk. Ask Eleazar to help for a longer stride between rests. Press **F** to steady the man when the gauge dips or to get moving after a stop. **E** sets him down at the marker.
- **Fish Baskets.** Take the halter with **E**. Walk west and let the donkey catch up before pressing **E** at the gate. Release the halter at the trailhead. Walk the switchbacks and speak to Menahem. Compare marks with **Q/F**, choose a load with **E** and remember his words for the market in Tiberias.
- **Seizure.** Decide what to say to the collector, what to do about Eleazar, and how to answer Tamar over supper. You cannot keep the boat that night.

## After the family meal

Press **K** to select a lead. Walk to the marker and press **E**. Visit Natan at the roof, an old friend by the Bethsaida road, Tamar at home, or the clerk at the booth. You can switch leads before the convoy and return to unfinished work. Press **T** to find [a bed](Design/Hours.md#a-place-to-sleep). Use **M** to travel through western Galilee, then **M** and **8** to return.

Simon and Andrew need crew. Net work, salting, hauling stone and ferrying cargo also pay. Good work on the roof can lead to another job. The clerk can redeem the boat if you bring enough money. Some problems take several evenings to put right.

When you are ready, follow **K**, then **8**, and speak to Eleazar at the caravan. The convoy is a commitment. You can finish work before you take the road south. At the river, look toward other travelers and press **Q** to hear them. The main marker leads you toward the water and the question of what you will report.

## Scope of this build

Both silent recordings use scripted controls in the standalone Unreal game with isolated saves. The new 24 fps reel starts at dawn after the rescue and cuts between selected encounters. The earlier Night Catch recording samples eight frames per second. The prologue is condensed. Five market characters use jointed upper bodies, head turns and gestures. Some older villagers still slide as they walk. Faces have limited movement and spoken names use temporary synthetic voices. The trip from the gate to the Arbel trailhead is a location transition. Several conversations, side jobs and the convoy still use written choices. The net and weather are scripted effects. Later acts use the story journal. The browser demo retains the earlier story.

## Recheck the build

Run these from the game folder with the local Unreal and C++ toolchain.

```powershell
python Tools/test_banks.py
python Tools/test_banks.py --fisher
python Tools/module_link.py
python Tools/test_roads_game.py --market --rest
python Tools/test_roads_game.py --night --full --retry
python Tools/test_roads_game.py --night --full --clerk --pentecost
python Tools/night_review.py Captures/20261213-203838
python Tools/market_review.py Captures/20261213-212528
python Tools/market_viewer_test.py
```

The Unreal tests run with rendering disabled and read back temporary checkpoints. They skip the player's campaign file. The review scripts check the recorded sessions and re-encode the videos. The last command tests the local video player.
