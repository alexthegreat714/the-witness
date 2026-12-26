// ACT 1 MAIN MISSION (end of Act 1): HALFWAY THERE
// Opens after Death and Taxes. Starts at the west end of the road into town, where a pilgrim family waits with a loaded donkey.
// Passover. The town is emptying for Jerusalem, and the family can't afford to go.
// Uses player_name and dt_choice.
VAR ht_pulled_out = ""
// 1 until this is over, then 2.
VAR act = 1

=== ht_start ===
// Morning. Pilgrims stream out of town singing. A potter, Shemaiah, waits with his wife Rivkah, their boy Avi and a loaded donkey.
"You're the one Yoezer sent? Good. Good." #speaker:shemaiah #tone:relieved, fussy
"Two denarii to see us down to the Jordan valley. After that the road's full of pilgrims, we'll be safe enough." #speaker:shemaiah #tone:businesslike
"Abba says you fought soldiers! Did you?" #speaker:avi #tone:excited, too loud
"Avi!" #speaker:rivkah #tone:sharp, embarrassed
* {dt_choice == "ride"} ["Don't believe everything you hear."]
    "Don't believe everything you hear." #speaker:player #tone:dry, uneasy
* {dt_choice != "ride"} ["Not me. I'm just a fisherman."]
    "Not me. I'm just a fisherman." #speaker:player #tone:amused
* [Say nothing.]
- -> ht_start_talk

= ht_start_talk
* ["Why not just walk with the other pilgrims?"]
    "Why not just walk with the other pilgrims?" #speaker:player #tone:curious
    "The crowds are thinner on the first day. And two denarii costs less than a funeral." #speaker:shemaiah #tone:fussy, practical
    -> ht_start_talk
* ["Have you been to Jerusalem before?"]
    "Have you been to Jerusalem before?" #speaker:player #tone:friendly, to Rivkah
    "Once, as a girl. You never forget the Temple in the morning sun." #speaker:rivkah #tone:warm, remembering
    -> ht_start_talk
+ ["Let's go."]
    "Let's go." #speaker:player #tone:ready
    "Come. If we're late to the lake road, we'll eat everyone's dust." #speaker:shemaiah #tone:impatient
    -> DONE

=== ht_road ===
// Walking south along the lake, past Tiberias, down into the Jordan valley. Pilgrims all around.
{shuffle:
- "I was glad when they said to me, let us go to the house of Adonai!" #speaker:pilgrim #tone:joyful, singing
- "They say there's a man down the river, in the wilderness, washing people in the Jordan. Wears camel hair." #speaker:pilgrim #tone:curious, gossiping
- "My cousin went down to hear him. Came back and paid back every man he owed." #speaker:pilgrim #tone:wondering
- "A prophet? There's been no prophet since Malachi." #speaker:pilgrim #tone:skeptical
- "Is the Temple bigger than the synagogue?" #speaker:avi #tone:curious
}
-> DONE

=== ht_rest ===
// A rest stop by the road at midday. The player can talk with the family while they eat.
* ["Who's this man at the river people keep talking about?"]
    "Who's this man at the river people keep talking about?" #speaker:player #tone:curious
    "Nobody knows. Some say a prophet. Some say a madman. My brother-in-law says both." #speaker:shemaiah #tone:dry, chewing
    -> ht_rest
* ["What will you do in Jerusalem, Avi?"]
    "What will you do in Jerusalem, Avi?" #speaker:player #tone:teasing
    "See the Temple! And the soldiers on the walls! And eat a whole lamb!" #speaker:avi #tone:excited
    "Your share of a lamb." #speaker:rivkah #tone:amused
    -> ht_rest
* [Sit down beside Rivkah.]
    "Why couldn't your family come this year?" #speaker:rivkah #tone:gentle
    * * ["The money's gone. All of it."]
        "The money's gone. All of it." #speaker:player #tone:quiet, honest
        "...Then may the next year be kinder to you." #speaker:rivkah #tone:soft
    * * ["Someone has to stay with the boat."]
        "Someone has to stay with the boat." #speaker:player #tone:light, lying
        // Rivkah looks at him a moment, and doesn't ask again.
    - - -> ht_rest
* ["What's on the donkey, Shemaiah?"]
    "What's on the donkey, Shemaiah?" #speaker:player #tone:curious
    "Pots. My best. Every pilgrim in Jerusalem needs a pot." #speaker:shemaiah #tone:proud
    "Every pilgrim in Jerusalem already has a pot." #speaker:rivkah #tone:dry
    "Then they'll need a better one." #speaker:shemaiah #tone:stubborn, wounded
    -> ht_rest
+ [Get back on the road.]
    -> DONE

=== ht_ford ===
// The ford where the pilgrim road crosses the Jordan. The river is high with spring rain. Hundreds push to cross at once.
"Don't push! There are children here!" #speaker:pilgrim #tone:shouting, frightened
"Hold the donkey! Hold it, it's going to bolt!" #speaker:shemaiah #tone:panicking
// The crowd surges. Avi goes under, and so does a stranger's girl a few steps away.
"Avi! AVI!" #speaker:rivkah #tone:screaming
-> DONE

=== ht_after_ford ===
// The player has pulled a child out of the water. The game sets ht_pulled_out to "avi", "girl" or "both" from what he did.
{
- ht_pulled_out == "both":
    "Both of them. You got both of them!" #speaker:rivkah #tone:sobbing, laughing
- ht_pulled_out == "avi":
    "Avi! Oh, Avi, my boy!" #speaker:rivkah #tone:sobbing, holding him
    // Downstream, a woman is wailing on the bank. Men are pulling a small body out of the shallows.
- ht_pulled_out == "girl":
    "My daughter! You brought her back to me!" #speaker:mahlah #tone:sobbing, clutching her
    // Shemaiah comes up the bank carrying Avi, coughing and white, but alive.
    "He caught a branch. Adonai was good to us today." #speaker:shemaiah #tone:shaking, grateful
}
-> DONE

=== ht_turning_back ===
// The Jordan valley. The pilgrim road climbs on toward Jerusalem. Shemaiah counts coins into the player's hand.
"Two denarii. And one more. Don't argue." #speaker:shemaiah #tone:gruff, moved
* ["Keep the extra. You'll need it in Jerusalem."]
    "Keep the extra. You'll need it in Jerusalem." #speaker:player #tone:warm
    "...Then I'll buy a lamb with your name on it." #speaker:shemaiah #tone:touched, gruff
* [Take the coins.]
- "Come with us! Come to Jerusalem!" #speaker:avi #tone:begging
* ["Maybe next year, Avi."]
    "Maybe next year, Avi." #speaker:player #tone:warm, wistful
* ["Somebody has to catch the fish you'll eat when you get home."]
    "Somebody has to catch the fish you'll eat when you get home." #speaker:player #tone:teasing
* ["Say a prayer for my sister when you're there. Her name is Tamar."]
    "Say a prayer for my sister when you're there. Her name is Tamar." #speaker:player #tone:quiet
    "Tamar. I'll remember. I promise." #speaker:avi #tone:serious, solemn
* [Ruffle his hair and say nothing.]
- "Go in peace, {player_name}. Shalom." #speaker:rivkah #tone:gentle
"Shalom." #speaker:player #tone:quiet
// He stands and watches the pilgrims climb the road until they're too small to see. Then he turns north, toward home.
-> END
