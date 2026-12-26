// ACT 1 MAIN MISSION (law road): BY THE LETTER OF THE LAW
// Starts at Yoezer the elder's courtyard, near the synagogue building site.
// Uses player_name, ezra_alive, gave_menahem_tablet and btl_choice.
VAR bb_witness_alive = true
VAR bb_how_persuaded = ""
VAR bb_paid_off = false

=== bb_yoezer ===
// Yoezer's courtyard. An old man with ink-stained fingers, reading in the shade.
"Hanan's son. Sit. You look like a man carrying a stone." #speaker:yoezer #tone:mild, observant
{
- ezra_alive && not gave_menahem_tablet && nq_choice != "sold" && nq_choice != "run":
    // The player shows him the tablet.
    "Greek numbers. The booth's mark." #speaker:yoezer #tone:slow, reading
- btl_choice == "copy":
    // The player shows him Yair's copy of the ledger.
    "The accounts, copied in a young hand. Two columns that don't agree." #speaker:yoezer #tone:slow, reading
- else:
    // The player has no writing to show. He tells Yoezer what he knows.
    "And you have nothing written. Only what you say." #speaker:yoezer #tone:careful
}
"You understand what this is. Avtalion collects for the tetrarch. Accuse him, and you put your hand in Antipas's purse." #speaker:yoezer #tone:grave, quiet
"The other elders won't hear it on your word alone. The Law asks for witnesses. Bring me a man who was cheated, who'll say it to Avtalion's face." #speaker:yoezer #tone:firm, kind
-> bb_yoezer_talk

= bb_yoezer_talk
* ["Why does it have to be a witness?"]
    "Why does it have to be a witness?" #speaker:player #tone:frustrated
    "One witness isn't enough to convict a man. It takes two or three. That's the Law, and it protects you as much as him." #speaker:yoezer #tone:patient
    -> bb_yoezer_talk
* ["Who else has he cheated?"]
    "Who else has he cheated?" #speaker:player #tone:low
    "Ask anyone who's borrowed from him. Start with the potter at the edge of town, Zakkai. He's angry enough." #speaker:yoezer #tone:dry
    -> bb_yoezer_talk
* ["What happens to you if you accuse the tetrarch's man?"]
    "What happens to you if you accuse the tetrarch's man?" #speaker:player #tone:concerned
    "I lose my seat on the bench. Or more than my seat." #speaker:yoezer #tone:calm, plain
    "I'm old. Ask me what scares me, and it isn't that." #speaker:yoezer #tone:faint smile
    -> bb_yoezer_talk
* ["Will you help me?"]
    "Will you help me?" #speaker:player #tone:earnest
    "I'll help you do it rightly. That isn't the same as helping you win." #speaker:yoezer #tone:kind, honest
    -> bb_yoezer_talk
+ ["I'll find you a witness."]
    "I'll find you a witness." #speaker:player #tone:determined
    -> DONE

=== bb_witness ===
// A potter's yard at the edge of town. Zakkai the potter, a heavy man with clay to the elbows.
"Avtalion? He wrote fifteen on my loan when I borrowed nine. Everyone knows he does it." #speaker:zakkai #tone:bitter, low
~ add_clue("bb_zakkai", "Zakkai the potter: borrowed nine denarii from Avtalion, and his accounts say fifteen.")
"And everyone knows what happens to a man who says so out loud." #speaker:zakkai #tone:afraid, turning back to his wheel
-> bb_witness_talk

= bb_witness_talk
* ["How do you know it says fifteen?"]
    "How do you know it says fifteen?" #speaker:player #tone:careful
    "My son can read. I can't. He read it to me twice, because I made him." #speaker:zakkai #tone:gruff
    -> bb_witness_talk
* ["What happens to a man who says so?"]
    "What happens to a man who says so?" #speaker:player #tone:quiet
    "Ask the widow of Yaakov the weaver." #speaker:zakkai #tone:flat, not looking up
    -> bb_witness_talk
+ [Ask him to come.]
    -> bb_witness_ask

= bb_witness_ask
* ["I'll walk you there myself, and I'll walk you home."]
    "I'll walk you there myself, and I'll walk you home." #speaker:player #tone:steady
    ~ bb_how_persuaded = "protect"
    "...You? You're a boy." #speaker:zakkai #tone:doubtful
    "I'm a boy who'll be standing next to you." #speaker:player #tone:firm
    "...Fine. Fine. Before I change my mind." #speaker:zakkai #tone:reluctant
* ["My sister's in his house because of a number he made up. How many more?"]
    "My sister's in his house because of a number he made up. How many more?" #speaker:player #tone:quiet, angry
    ~ bb_how_persuaded = "justice"
    // Zakkai stops the wheel.
    "...My daughter's next, if I can't pay by the rains. All right. All right." #speaker:zakkai #tone:shaken, decided
* ["If the elders cut the debt, you keep six denarii."]
    "If the elders cut the debt, you keep six denarii." #speaker:player #tone:practical
    ~ bb_how_persuaded = "money"
    "Six denarii is six denarii. I'll come." #speaker:zakkai #tone:grudging
* ["Then stay at your wheel. I'll find someone braver."]
    "Then stay at your wheel. I'll find someone braver." #speaker:player #tone:cold, turning to go
    ~ bb_how_persuaded = "pride"
    "...Braver? Braver than me?" #speaker:zakkai #tone:stung
    "I'll come. If only to see your face when they laugh at you." #speaker:zakkai #tone:angry, wiping his hands
- -> DONE

=== bb_ambush ===
// Dusk. The lanes between the potter's yard and Yoezer's courtyard. Three men step out of a doorway.
"Going somewhere, potter?" #speaker:gedaliah #tone:friendly, menacing
"Go home and make pots. You're not much use with a broken hand." #speaker:gedaliah #tone:cold
* ["Stay behind me!"]
    "Stay behind me!" #speaker:player #tone:shouting
    // The fight through the alleys. The player has to keep Zakkai alive and get him to the courtyard.
    -> DONE
* ["He's going to the elders. Touch him and you'll answer to them."]
    "He's going to the elders. Touch him and you'll answer to them." #speaker:player #tone:steady, loud
    "The elders? Ha! The elders answer to Avtalion." #speaker:gedaliah #tone:laughing
    // The fight through the alleys.
    -> DONE
* [Hold out a handful of coins.]
    "...A fisherman's coins? For three of us?" #speaker:gedaliah #tone:contemptuous, counting
    "...Fine. We never saw you." #speaker:gedaliah #tone:pocketing it, shrugging
    ~ bb_paid_off = true
    // They step back into the doorway. No fight.
    -> DONE

=== bb_hearing ===
// Yoezer's courtyard, lamps lit. Yoezer and two other elders sit on a stone bench.
"Speak, Zakkai son of Shimon. Before Adonai and these men." #speaker:yoezer #tone:formal, grave
"I borrowed nine. He wrote fifteen. I can't read, but my son can. He read it to me." #speaker:zakkai #tone:shaking, then steady
// The other elders look at each other.
"This is serious. But the harvest taxes go to Tiberias in three days. If we summon Avtalion now, the tetrarch will hear of it before we do." #speaker:elder #tone:nervous, cautious
"After the convoy, then. We'll summon him after the convoy." #speaker:elder #tone:relieved to delay
* ["Three days is time enough for him to burn every scroll he has."]
    "Three days is time enough for him to burn every scroll he has." #speaker:player #tone:urgent
    "And time enough for the tetrarch to burn us, if we're hasty." #speaker:elder #tone:sharp
* ["After the convoy. But you'll summon him. Swear it."]
    "After the convoy. But you'll summon him. Swear it." #speaker:player #tone:firm, to Yoezer
    "On my name. After the convoy." #speaker:yoezer #tone:grave
* [Say nothing.]
- "...After the convoy." #speaker:yoezer #tone:tired, not happy
// Yoezer walks the player to the gate of the courtyard.
"You did this properly, {player_name}. Even if properly is slow." #speaker:yoezer #tone:quiet, sincere
-> END

=== bb_witness_lost ===
// If Zakkai dies in the alleys.
~ bb_witness_alive = false
"A dead man testifies to nothing. Adonai rest him." #speaker:yoezer #tone:heavy, grieving
"And now no one else will come forward. You understand that." #speaker:yoezer #tone:quiet, bitter
* ["It's my fault. I talked him into it."]
    "It's my fault. I talked him into it." #speaker:player #tone:broken
    "The fault is with the men who held the knives." #speaker:yoezer #tone:firm, gentle
* ["Then I'll find another way."]
    "Then I'll find another way." #speaker:player #tone:hard
    "...Be careful which way you find." #speaker:yoezer #tone:quiet
* [Say nothing.]
- -> END
