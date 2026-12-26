// ACT 2 SIDE QUEST: TOMORROW'S BREAD (the seed grain)
// Starts at Zadok's farm in the hills outside town.
// Sets tb_saved, which decides in Act 3 or 4 whether the farm survived or is Ishmael's.
VAR tb_saved = false

=== tb_start ===
// A small farm. Two children eat porridge by the door. Their mother scoops it from a sealed jar.
"Don't look at me like that. I know it's the seed." #speaker:zadok #tone:ashamed, defensive
"What should I do, let them go hungry so the field eats instead?" #speaker:zadok #tone:angry, tired
"I borrowed from Ishmael in the spring. If the field isn't sown when the rains come, it's his. It's in the contract." #speaker:zadok #tone:flat
// A man in a good cloak stops at the gate on his way past. Ishmael's man.
"Mind you sow, Zadok. My master would hate to see good land go idle." #speaker:nadab #tone:pleasant, empty
~ add_clue("tb_contract", "Zadok borrowed from Ishmael. If his field isn't sown when the rains come, Ishmael takes it. His family is eating the seed.")
-> tb_start_talk

= tb_start_talk
* ["How much seed is left?"]
    "How much seed is left?" #speaker:player #tone:quiet
    // Peninnah, Zadok's wife, tips the jar toward him. A hand's depth of grain in the bottom.
    "A month ago it was full. A handful a day. Then two." #speaker:peninnah #tone:flat
    -> tb_start_talk
* ["Did you read the contract before you signed?"]
    "Did you read the contract before you signed?" #speaker:player #tone:careful
    "I can't read. My wife can. She read it to me after." #speaker:zadok #tone:ashamed
    "He said it was only words." #speaker:peninnah #tone:bitter
    -> tb_start_talk
* [Look at the children.]
    "Are you going to eat our porridge too?" #speaker:micah #tone:suspicious, guarding his bowl
    "Micah! Manners!" #speaker:peninnah #tone:mortified
    -> tb_start_talk
+ ["I'll find you seed."]
    "I'll find you seed." #speaker:player #tone:steady
    "Where? There's no grain in Galilee this summer." #speaker:zadok #tone:disbelieving
    "...If you can, I'll owe you my land." #speaker:zadok #tone:quiet, hoping despite himself
    -> DONE
+ ["I'm sorry, Zadok. I can't help you."]
    "I'm sorry, Zadok. I can't help you." #speaker:player #tone:heavy, honest
    "No. Nobody can." #speaker:zadok #tone:hollow
    -> END

=== tb_thresher ===
// One way to get seed: three days at a threshing floor in Gennesaret. (He can also buy it, dearly, from Hilkiah.)
"Three days on the threshing floor and you can take a measure of seed wheat. Good seed. Not this year's rubbish." #speaker:shamma #tone:gruff, fair
"Three days. Not two and a half." #speaker:shamma #tone:dry
* ["Three days. Done."]
    "Three days. Done." #speaker:player #tone:steady
    "Ha. We'll see what you say on the second." #speaker:shamma #tone:amused
* ["Could I do it in two, if I work through the nights?"]
    "Could I do it in two, if I work through the nights?" #speaker:player #tone:eager
    "You could die in two. Three." #speaker:shamma #tone:flat
- -> DONE

=== tb_seed ===
// The player brings the seed wheat to the farm.
~ tb_saved = true
"Seed wheat. Real seed!" #speaker:zadok #tone:stunned
// Zadok's wife takes the jar of seed out of the kitchen and puts it high on a shelf.
"Not one more handful goes in the pot. Not one!" #speaker:peninnah #tone:fierce, tearful
"After the first rains, I sow. Ishmael can choke on his contract." #speaker:zadok #tone:fierce, laughing
* ["Ishmael's man will be watching."]
    "Ishmael's man will be watching." #speaker:player #tone:warning
    "Then let him watch me sow. I'll wave." #speaker:zadok #tone:grim, delighted
* ["Sow it deep."]
    "Sow it deep." #speaker:player #tone:warm
    "Deep enough to reach the other side of the world." #speaker:zadok #tone:laughing
* [Ruffle the boy's hair.]
    "Is it ours now? The seed?" #speaker:micah #tone:hopeful
    "It's ours. Hands off it." #speaker:peninnah #tone:fierce, smiling
- -> END
