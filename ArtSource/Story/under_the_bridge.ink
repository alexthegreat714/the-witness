// ANYTIME SIDE QUEST: WATER UNDER THE BRIDGE (the dammed stream)
// Starts at dawn at the stream below town, where families fight over the last of the water.
// The landowner is Phineas, the same man whose foreman drives off the gleaners in What Remains.
VAR wub_way = ""

=== wub_dawn ===
// The stream, low and brown. Women and boys with jars, shoving for the deepest pool.
"I was here first! Before the cocks!" #speaker:salome #tone:shrill, elbowing
"You were here first yesterday, and the day before! Do you sleep in the stream?" #speaker:townswoman #tone:furious
"Hanan's boy! Tell her! Tell her I was first!" #speaker:salome #tone:indignant
-> wub_dawn_talk

= wub_dawn_talk
* ["Why is it so low? It's not that dry."]
    "Why is it so low? It's not that dry." #speaker:player #tone:puzzled
    "Everybody knows why. Phineas dammed it above the mill to water his orchard." #speaker:salome #tone:bitter, for once agreeing with everyone
    "Everybody knows, and nobody does anything." #speaker:townswoman #tone:flat
    ~ add_clue("wub_dam", "Phineas has dammed the stream above the mill to water his orchard.")
    -> wub_dawn_talk
* ["Salome, let her fill her jar first."]
    "Salome, let her fill her jar first." #speaker:player #tone:mild
    "First! After everything I've done for your family!" #speaker:salome #tone:mortally wounded
    -> wub_dawn_talk
* ["There's enough for both of you if you stop shoving."]
    "There's enough for both of you if you stop shoving." #speaker:player #tone:patient
    "There's enough for nobody, that's the trouble." #speaker:townswoman #tone:tired
    -> wub_dawn_talk
+ [Walk upstream.]
    -> DONE

=== wub_dam ===
// Above the mill. A wall of stones and packed earth across the stream, and a channel cut into Phineas's orchard. A watchman sits in the shade with a stick.
"Phineas's water. Phineas's orchard. Go home, fisherman." #speaker:gaal #tone:lazy
-> wub_dam_talk

= wub_dam_talk
* ["The whole town drinks from this stream."]
    "The whole town drinks from this stream." #speaker:player #tone:hard
    "The whole town doesn't pay me. Phineas does." #speaker:gaal #tone:shrugging
    -> wub_dam_talk
* ["How long have you watched it?"]
    "How long have you watched it?" #speaker:player #tone:casual
    "Every day, till sundown. Nights, the stones watch themselves." #speaker:gaal #tone:yawning
    ~ add_clue("wub_watch", "Phineas's watchman guards the dam until sundown. Not at night.")
    -> wub_dam_talk
+ [Walk away.]
    -> wub_choose

= wub_choose
* [Come back at night and break the dam.]
    ~ wub_way = "broke"
    -> DONE
* [Take it to the elders.]
    ~ wub_way = "elders"
    -> wub_elders
* [Leave it alone.]
    ~ wub_way = "left"
    -> END

=== wub_night ===
// Night. The player pulls stones out of the dam one by one. The water starts to push.
"Come on... come on..." #speaker:player #whisper #tone:straining
// The dam goes with a roar. The stream runs full toward town.
-> DONE

=== wub_morning ===
// Dawn at the stream below town. Full and running.
"Look! Look at it!" #speaker:salome #tone:overjoyed
"Somebody broke Phineas's dam in the night. Adonai bless whoever it was." #speaker:townswoman #tone:laughing
"Adonai bless them, and Adonai help them if Phineas finds out." #speaker:salome #tone:delighted, gossiping already
-> END

=== wub_elders ===
// Yoezer's courtyard.
"Phineas eats at the tetrarch's table in Tiberias. If we tell him to take down his dam, he'll laugh." #speaker:yoezer #tone:tired, honest
"But the Law is on the town's side. And the elders can stand at the dam in front of everyone." #speaker:yoezer #tone:thinking
* ["Then stand there. All of you. With the whole town behind you."]
    "Then stand there. All of you. With the whole town behind you." #speaker:player #tone:steady
    "...An old man's knees, at a dam, at dawn. Very well." #speaker:yoezer #tone:dry, decided
* ["He'll only build it again."]
    "He'll only build it again." #speaker:player #tone:doubtful
    "Then we'll stand there again. That's how the Law works, when it works. Slowly, and in public." #speaker:yoezer #tone:patient
- // At dawn, the elders and half the town stand at the dam while Phineas's watchman takes it down, stone by stone.
-> END
