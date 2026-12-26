// ACT 2 MAIN MISSION (opening): HEAVY LIFTING
// A year after Act 1. Starts at the synagogue building site in Capernaum, where Hanan hauls stone for day wages.
// Uses player_name and dt_choice.
VAR hl_promised = false

=== hl_site ===
// Midmorning. The black basalt walls of the new synagogue are waist high. Men haul stone on their backs and on a rope hoist. Hanan is among them, grey with dust.
"There he is. Grab the other end of this, before it grabs my back." #speaker:hanan #tone:strained, cheerful
// The player takes the other end of a stone and they carry it together.
"A year of this. A year of carrying other men's stones while other men fish my boat." #speaker:hanan #tone:dry, tired
-> hl_site_talk

= hl_site_talk
* ["How's your back, Abba?"]
    "How's your back, Abba?" #speaker:player #tone:teasing, concerned
    "Old. Like the rest of me. It complains, I ignore it, we get along." #speaker:hanan #tone:wry
    -> hl_site_talk
* ["Did you see the boat go out this morning?"]
    "Did you see the boat go out this morning?" #speaker:player #tone:low
    "I saw it come in. Eleven baskets. Eleven, and not a fish of them ours." #speaker:hanan #tone:quiet, bitter
    -> hl_site_talk
* ["Where's Eleazar been?"]
    "Where's Eleazar been?" #speaker:player #tone:careful
    "Out. He comes home with coins, and I don't ask where from. Adonai forgive me, I don't ask." #speaker:hanan #tone:heavy
    -> hl_site_talk
* ["Is it true the centurion is paying for the stone?"]
    "Is it true the centurion is paying for the stone?" #speaker:player #tone:curious
    "Half of it. A Gentile, building us a house of prayer. Yoezer says the world is upside down. Yoezer says that about everything." #speaker:hanan #tone:amused
    -> hl_site_talk
* ["Have you seen Tamar this week?"]
    "Have you seen Tamar this week?" #speaker:player #tone:soft
    "Through the gate. She waved with a broom in her hand. She's taller." #speaker:hanan #tone:fond, then quiet
    "A year taller, and I wasn't there for any of it." #speaker:hanan #tone:very quiet
    -> hl_site_talk
+ [Pick up the next stone.]
    "That's my boy. One more, then bread." #speaker:hanan #tone:warm
    -> hl_rope

=== hl_rope ===
// The hoist. A big block swings up toward the scaffolding. A worker steadies it from below.
"Up! Up! Steady... steady..." #speaker:asher #tone:shouting directions
// A crack. One strand of the rope parts, then another.
"Rope! The rope's going!" #speaker:obed #tone:screaming
// The player pulls the worker clear. The block comes down. Hanan is under it.
"Abba! ABBA!" #speaker:player #tone:screaming
"My leg... I can't... I can't move it..." #speaker:hanan #tone:shock, gasping
* [Get your shoulder under the stone and lift.]
    "Help me! Lift! All of you, lift!" #speaker:player #tone:straining, desperate
    // Workers crowd in. The stone rolls off.
* [Kneel and hold his head still.]
    "Don't move. Don't move, Abba. I'm here." #speaker:player #tone:shaking, gentle
    "Where would I go?" #speaker:hanan #tone:faint, trying to smile
    // Workers heave the stone off him.
* ["Get a door! Something to carry him on!"]
    "Get a door! Something to carry him on!" #speaker:player #tone:yelling, taking charge
    "Here! Take the scaffold board!" #speaker:obed #tone:frantic
- "He pushed me clear. He pushed me and the stone came down on his father." #speaker:obed #tone:stunned, to the crowd
"Don't... don't tell your mother I was careless." #speaker:hanan #tone:weak, gritting his teeth
-> hl_carry

=== hl_carry ===
// The player and two workers carry Hanan through the streets on a board, toward Old Yohana's house by the well.
{shuffle:
- "Make way! Make way!" #speaker:player #tone:shouting
- "Out of the road! Move!" #speaker:obed #tone:shouting
- "Is that Hanan? Adonai help him." #speaker:townswoman #tone:shocked
}
-> DONE

=== hl_yohana ===
// Yohana's house. She has Hanan on a mat and her hands on his leg before anyone can speak.
"Broken. Clean, at least. And something in his back he'll be feeling for a long time." #speaker:yohana #tone:brisk, grave
"He won't work for months. Maybe not this year." #speaker:yohana #tone:plain
// Miriam pushes through the door.
"Hanan! Hanan, what did you do?" #speaker:miriam #tone:frightened, angry with fear
"I caught a stone. Badly." #speaker:hanan #tone:weak, rueful
-> hl_yohana_talk

= hl_yohana_talk
* ["Will he walk again?"]
    "Will he walk again?" #speaker:player #tone:quiet
    "If Adonai is kind, and if he does what I tell him. Which he won't." #speaker:yohana #tone:dry
    "I'll make him." #speaker:miriam #tone:fierce
    -> hl_yohana_talk
* ["What does he need?"]
    "What does he need?" #speaker:player #tone:practical
    "Splints. Rest. And medicine from Tiberias for the pain, or he won't sleep. Myrrh, and worse things. None of it cheap." #speaker:yohana #tone:matter-of-fact
    -> hl_yohana_talk
* ["How much?"]
    "How much?" #speaker:player #tone:low
    "Two denarii for the first month. More after, if the back goes bad." #speaker:yohana #tone:honest
    // Miriam closes her eyes.
    -> hl_yohana_talk
+ ["I'll pay for it."]
    "I'll pay for it." #speaker:player #tone:steady
    ~ hl_promised = true
    "With what?" #speaker:miriam #tone:not unkind, desperate
    "With whatever it takes." #speaker:player #tone:quiet
    -> hl_night
+ [Take Imma's hand.]
    // Miriam holds on hard. She doesn't cry. Not here.
    -> hl_night

=== hl_night ===
// That night. Hanan lies on his mat at home, splinted and grey. Miriam has gone out for water.
"So. You're the man of the house now. Adonai help you." #speaker:hanan #tone:weak, wry
* ["Adonai help us both."]
    "Adonai help us both." #speaker:player #tone:tired, half smiling
    "Ha. Yes. Him first." #speaker:hanan #tone:faint laugh, wincing
* ["I'll get the boat back, Abba."]
    "I'll get the boat back, Abba." #speaker:player #tone:low, determined
    "Don't promise me things. Promise me you'll eat." #speaker:hanan #tone:gentle
* ["You saved that man's life."]
    "You saved that man's life." #speaker:player #tone:quiet
    "No. You did. I just stood in the wrong place." #speaker:hanan #tone:tired, proud
* [Sit with him until he sleeps.]
    // He reaches for the player's hand in the dark, and falls asleep holding it.
- -> END
