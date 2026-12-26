// ACT 2 SIDE QUEST: A BITTER PILL (the healers)
// Starts at the family house, when Old Yohana admits her treatment isn't working.
// Uses player_name and trust_eleazar. Sets bp_choice, which shapes Hanan's recovery and reputations.
VAR bp_choice = ""

=== bp_yohana ===
// Hanan, grey and sweating on his mat. Yohana washes her hands in the yard, not looking at the player.
"The back's gone bad. The fever comes and goes. My herbs aren't enough for this." #speaker:yohana #tone:quiet, honest
"I don't say that often. Don't make me say it twice." #speaker:yohana #tone:gruff
-> bp_yohana_talk

= bp_yohana_talk
* ["Who could help him?"]
    "Who could help him?" #speaker:player #tone:urgent
    "Two men. Old Nakdimon, who was a healer in Herod's wars and lives with the men in the caves at Arbel now." #speaker:yohana #tone:careful
    "Or the Greek physician in Tiberias. Better than either of us. Costs more than your boat." #speaker:yohana #tone:dry
    -> bp_yohana_talk
* ["Is he going to die?"]
    "Is he going to die?" #speaker:player #tone:very quiet
    "Not this week. After that, I don't promise things." #speaker:yohana #tone:plain
    -> bp_yohana_talk
* ["Does Abba know?"]
    "Does Abba know?" #speaker:player #tone:low
    "He knows. He told me to tell you it's nothing. I'm too old to lie for men." #speaker:yohana #tone:wry
    -> bp_yohana_talk
+ [Decide.]
    -> bp_choose

= bp_choose
* [Bring Nakdimon down from Arbel.]
    ~ bp_choice = "arbel"
    -> DONE
* {purse >= 144} [Bring the Greek physician from Tiberias.]
    ~ bp_choice = "physician"
    -> DONE
* ["Keep trying, Yohana. I trust you."]
    "Keep trying, Yohana. I trust you." #speaker:player #tone:quiet
    ~ bp_choice = "yohana"
    "...Then pray hard, boy. Both of us will." #speaker:yohana #tone:moved, gruff
    -> DONE

=== bp_arbel ===
// The caves at Arbel. Eleazar is at the cave mouth, as if he knew the player was coming.
"You're here for Nakdimon. Imma sent word." #speaker:eleazar #tone:low, worried
"He's old, and the patrols are thick on the valley road. You'll have to bring him down at night." #speaker:eleazar #tone:serious
// Nakdimon, white-bearded and sharp-eyed, is already packing a bag of jars.
"Hanan's son. I set your grandfather's arm once. He screamed like a goat. Let's go." #speaker:nakdimon #tone:brisk, amused
-> DONE

=== bp_sneak ===
// The valley road at night. The player leads Nakdimon past patrol fires.
{stopping:
- "Slower, boy. My knees are older than your town." #speaker:nakdimon #whisper #tone:grumbling
- "Fire ahead. We go around through the rocks." #speaker:player #whisper #tone:low
- "I used to do this for Herod's army, you know. They paid better." #speaker:nakdimon #whisper #tone:dry
}
-> DONE

=== bp_physician ===
// A fine house in Tiberias. The Greek physician, Asklepiades, in clean linen, looks at the player's hands and then at his own.
"A fisherman. From Capernaum. With a father." #speaker:asklepiades #tone:bored, precise
"Five denarii for the journey. Five for the work. Paid before I leave this room." #speaker:asklepiades #tone:flat
* {purse >= 160} ["Ten denarii. All right."]
    "Ten denarii. All right." #speaker:player #tone:heavy
    "...You have it? Hm. Then I'll fetch my case." #speaker:asklepiades #tone:surprised
* ["Eight. And I'll carry your case the whole way."]
    "Eight. And I'll carry your case the whole way." #speaker:player #tone:bargaining
    "Nine, and you carry it carefully." #speaker:asklepiades #tone:faintly amused
* {purse >= 160} ["He's dying. Does that cost extra?"]
    "He's dying. Does that cost extra?" #speaker:player #tone:bitter
    "Dying costs nothing. Not dying is what costs ten denarii." #speaker:asklepiades #tone:cool, not unkind
- -> DONE

=== bp_after ===
// Days later. Hanan, sitting up, eating broth for the first time in weeks.
{
- bp_choice == "arbel":
    "That old goat Nakdimon. He told me I screamed like my father. I did not." #speaker:hanan #tone:weak, indignant, alive
    "You did." #speaker:miriam #tone:quiet, smiling
- bp_choice == "physician":
    "A Greek in my house. In my house! Your grandfather would have died first." #speaker:hanan #tone:weak, grumbling
    "Your grandfather did die first. Eat your broth." #speaker:miriam #tone:dry
- else:
    "Yohana's foul tea. Every morning. I'd rather have the fever back." #speaker:hanan #tone:weak, grumbling
    "Drink it." #speaker:yohana #tone:flat, from the door
}
-> END
