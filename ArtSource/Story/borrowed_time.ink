// ACT 2 ROAD JOB (any road): BORROWED TIME
// Always on offer. Starts at Ishmael of Chorazin's stall under the awning.
// Uses player_name. The game handles the amount owed and the due date.
VAR bt_borrowed = 0
// The game says which of the two he says.
VAR bt_line = 0
=== bt_offer ===
"Hanan's boy. With a face like that, you're either in love or in debt. Sit." #speaker:ishmael #tone:smooth, amused
-> bt_offer_talk
= bt_offer_talk
* ["What are your terms?"]
"What are your terms?" #speaker:player #tone:flat
"Simple. You borrow ten, you bring me fifteen by the harvest feast. Twenty, you bring thirty." #speaker:ishmael #tone:pleasant
    -> bt_offer_talk
* ["And if I can't pay?"]
"And if I can't pay?" #speaker:player #tone:careful
"Then your word, written down, belongs to me. And what's written can be called in any way I like." #speaker:ishmael #tone:mild, smiling
    ~ add_clue("bt_terms", "Ishmael's loan: borrow ten, repay fifteen by the harvest feast. If not, \"your word, written down, belongs to me.\"")
    -> bt_offer_talk
* ["That's robbery."]
"That's robbery." #speaker:player #tone:angry
"Robbery is when you don't agree. You're sitting at my table." #speaker:ishmael #tone:unbothered
    -> bt_offer_talk
+ ["Ten."]
"Ten." #speaker:player #tone:heavy
    ~ bt_borrowed = 10
-> bt_sign
+ ["Twenty."]
"Twenty." #speaker:player #tone:heavy
    ~ bt_borrowed = 20
-> bt_sign
+ ["Not today."]
"Not today." #speaker:player #tone:standing up
"My table's always here. Summer's shorter than you think." #speaker:ishmael #tone:pleasant
    -> END
= bt_sign
// Ishmael pushes a sheet and a reed pen across the table.
"Your mark. Here." #speaker:ishmael #tone:businesslike
* [Make your mark.]
"A pleasure, as always." #speaker:ishmael #tone:warm, counting out coins
* ["Read it to me first."]
"Read it to me first." #speaker:player #tone:hard
"'I, son of Hanan, owe Ishmael of Chorazin...' and the sum, and the day, and the usual words. Satisfied?" #speaker:ishmael #tone:smooth, reading quickly
"...What are the usual words?" #speaker:player #tone:suspicious
"The kind every man signs. Your father signed them once. Your mark, please." #speaker:ishmael #tone:patient, smiling
- -> END
=== bt_reminder ===
// When the due date is near. Ishmael passes the player in the street.
{ bt_line:
- 0: "The harvest feast is coming, fisherman. I count the days so you don't have to." #speaker:ishmael #tone:pleasant
- 1: "Lovely weather. Dry. Good for counting coins." #speaker:ishmael #tone:smiling
}
-> DONE
