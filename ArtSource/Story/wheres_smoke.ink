// ANYTIME SIDE QUEST: WHERE THERE'S SMOKE (the burned field)
// Starts at dawn in a blackened barley field outside town, where two neighbors are about to fight.
// Can set up the Act 3 feud hearing.
VAR wts_truth = ""
VAR wts_found_path = false

=== wts_field ===
// Smoke still rising from a field burned to stubble. Uzziel, the owner, has his neighbor Ira by the collar.
"You did this! You've wanted my boundary stone for ten years!" #speaker:uzziel #tone:furious, shaking him
"I was asleep! Ask my wife! Ask anybody!" #speaker:ira #tone:frightened, angry
// Uzziel's son, Gad, stands at the back of the crowd, white as milk.
-> wts_field_talk

= wts_field_talk
* ["When did it start?"]
    "When did it start?" #speaker:player #tone:practical
    "The middle of the night. The dogs woke us. By then it was the whole east end of the field." #speaker:uzziel #tone:hoarse
    ~ add_clue("wts_east", "Uzziel's field caught fire in the middle of the night, at the east end first.")
    -> wts_field_talk
* ["What's this about a boundary stone?"]
    "What's this about a boundary stone?" #speaker:player #tone:curious
    "His father moved it. My father moved it back. Now it's his turn, apparently." #speaker:ira #tone:bitter
    -> wts_field_talk
* [Look at Gad.]
    // The boy looks away, fast.
    -> wts_field_talk
+ ["Let me look around before anyone hits anyone."]
    "Let me look around before anyone hits anyone." #speaker:player #tone:calm
    "...Look, then. And then I'll hit him." #speaker:uzziel #tone:grim, letting go
    -> DONE

=== wts_clue_lamp ===
// The game runs this when the player finds a broken clay lamp in the ash at the east end of the field.
~ add_clue("wts_lamp", "A broken clay lamp in the ash at the east end of Uzziel's field.")
-> DONE

=== wts_clue_path ===
// The game runs this when the player finds the trampled path through the barley toward the road to the next village.
~ wts_found_path = true
~ add_clue("wts_path", "A path trampled through the burned barley, toward the road to the next village. Smaller feet than a grown man's.")
-> DONE

=== wts_gad ===
// Behind Uzziel's house. Gad, fifteen, sitting on the wall, picking at his hands.
"I didn't do anything." #speaker:gad #tone:quick, scared
-> wts_gad_talk

= wts_gad_talk
* ["Where were you last night?"]
    "Where were you last night?" #speaker:player #tone:mild
    "Asleep. Where else?" #speaker:gad #tone:too fast
    -> wts_gad_talk
* ["You've got burns on your hands."]
    "You've got burns on your hands." #speaker:player #tone:quiet
    // Gad hides his hands under his arms.
    "From the cooking fire." #speaker:gad #tone:small
    -> wts_gad_talk
* {wts_found_path} ["Who lives in the next village, Gad?"]
    "Who lives in the next village, Gad?" #speaker:player #tone:knowing, gentle
    // Gad goes red to the ears.
    "...Her name's Adah. I took a lamp so I wouldn't fall. I tripped in the barley and it broke and it went up so fast. So fast." #speaker:gad #tone:breaking, ashamed
    ~ wts_truth = "known"
    "Abba's going to kill Ira for it. And it was me." #speaker:gad #tone:miserable
    -> wts_gad_choose
+ [Leave him alone.]
    -> DONE

= wts_gad_choose
* ["Then tell him. Today. Before he does something he can't take back."]
    "Then tell him. Today. Before he does something he can't take back." #speaker:player #tone:firm, kind
    ~ wts_truth = "confessed"
    "...Will you come with me?" #speaker:gad #tone:small
    "I'll stand right behind you." #speaker:player #tone:steady
* [Go and tell Uzziel yourself.]
    ~ wts_truth = "told"
    "No! No, please!" #speaker:gad #tone:panicking
* ["Nobody has to know. Ira will live."]
    "Nobody has to know. Ira will live." #speaker:player #tone:uneasy
    ~ wts_truth = "hidden"
    "...Thank you. Thank you." #speaker:gad #tone:relieved, not looking at him
- -> wts_end

= wts_end
{
- wts_truth == "confessed":
    // Uzziel listens to his son with his face in his hands. Then he goes next door, and stands at Ira's gate for a long time before he knocks.
    "I owe you an apology. And a boundary stone, maybe." #speaker:uzziel #tone:rough, ashamed
    "Keep the stone. Just keep your boy away from lamps." #speaker:ira #tone:dry, relieved
- wts_truth == "told":
    "My son? My own son?" #speaker:uzziel #tone:stunned, then furious
    // Gad won't look at the player when they pass in the street.
- else:
    // Uzziel and Ira don't speak. The feud goes on.
    "It's not over, Ira. It's never over." #speaker:uzziel #tone:cold, across the wall
}
-> END
