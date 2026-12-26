// SIDE QUEST: TABLE FOR ONE (the ledger)
// Starts at the customs booth, where Yair keeps the ledger by day. He eats alone at night on the shore.
VAR yair_talks = 0
VAR tf_choice = ""

=== tf_first ===
// Evening. Yair sits on an upturned basket, eating bread alone. People walk wide around him.
"If you're going to spit, do it and go. I've had worse today." #speaker:yair #tone:tired, defensive, not looking up
* [Sit down beside him.]
    ~ yair_talks += 1
    "...You're sitting. Why are you sitting?" #speaker:yair #tone:suspicious, startled
    "My legs are tired." #speaker:player #tone:easy
    "Hm." #speaker:yair #tone:wary, but not leaving
* ["Nobody's spitting. Is that bread any good?"]
    "Nobody's spitting. Is that bread any good?" #speaker:player #tone:mild
    ~ yair_talks += 1
    "...It's dry. Do you want some?" #speaker:yair #tone:surprised, uncertain
* [Leave him a piece of your fish and walk on.]
    // Yair stares at the fish, then at the player's back.
* [Walk on.]
- -> DONE

=== tf_talk ===
// Later evenings. The game diverts here each time the player sits with Yair.
~ yair_talks += 1
{ yair_talks:
- 2: -> tf_talk2
- 3: -> tf_talk3
- 4: -> tf_slip
- else: "Same basket, same bread. You're the only one who ever sits." #speaker:yair #tone:warm, a little embarrassed
}
-> DONE

= tf_talk2
"My father says people hate us because they're jealous. I don't think that's why." #speaker:yair #tone:quiet, honest
* ["Why do you think they do?"]
    "Why do you think they do?" #speaker:player #tone:curious
    "Because we take and we never give anything back. Not even a good morning." #speaker:yair #tone:plain
* ["I hated you. At first."]
    "I hated you. At first." #speaker:player #tone:honest
    "I know. You looked at me the way everybody does." #speaker:yair #tone:unbothered, tired
* [Say nothing. Eat.]
- -> DONE

= tf_talk3
"I like the numbers. Numbers don't look at you like you're dirt. They just add up." #speaker:yair #tone:shy, almost smiling
* ["Could you teach me?"]
    "Could you teach me?" #speaker:player #tone:interested
    "...You'd want to learn? From me?" #speaker:yair #tone:startled, pleased
    // He scratches figures in the sand with a stick until it's too dark to see.
* ["Numbers took my father's boat."]
    "Numbers took my father's boat." #speaker:player #tone:low
    "No. People did. Numbers don't do anything on their own." #speaker:yair #tone:quiet, careful
* ["They do add up. That's the trouble."]
    "They do add up. That's the trouble." #speaker:player #tone:dry
    "Ha. Yes. Yes, they do." #speaker:yair #tone:laughing, surprised at himself
- -> DONE

=== tf_slip ===
// Yair, after a long silence.
"Your father's debt. Twenty denarii, wasn't it?" #speaker:yair #tone:hesitant, low
"Thirty-two, the steward said." #speaker:player #tone:bitter
"It was twenty. I wrote twenty. My father wrote it again, in his own hand, the next week." #speaker:yair #tone:ashamed, barely audible
"He does it to everyone who can't read. I've watched him do it for two years." #speaker:yair #tone:miserable
-> tf_slip_talk

= tf_slip_talk
* ["How do you know it was him?"]
    "How do you know it was him?" #speaker:player #tone:hard
    "I copy every column. I know my hand and I know his. His sevens lean." #speaker:yair #tone:low, certain
    ~ add_clue("tf_hand", "Yair copies the accounts. He says his father rewrote the debts in his own hand. Avtalion's sevens lean.")
    -> tf_slip_talk
* ["Why tell me now?"]
    "Why tell me now?" #speaker:player #tone:quiet
    "Because you sit." #speaker:yair #tone:simple, not looking at him
    -> tf_slip_talk
+ ["Then we tell the whole town. In the market, tomorrow."]
    "Then we tell the whole town. In the market, tomorrow." #speaker:player #tone:angry, decided
    ~ tf_choice = "expose"
    "In the market? He's my father, {player_name}." #speaker:yair #tone:frightened
    -> tf_expose
+ [Thank him, and take it to Avtalion yourself.]
    "Thank you, Yair." #speaker:player #tone:quiet, already thinking
    ~ tf_choice = "blackmail"
    -> DONE
+ ["Could we fix it? You and me, quietly. Put the true numbers back."]
    "Could we fix it? You and me, quietly. Put the true numbers back." #speaker:player #tone:low, careful
    ~ tf_choice = "fix"
    "...It would take weeks. Every column of every scroll. But I could. If someone helped." #speaker:yair #tone:scared, hopeful
    -> tf_fix
+ [Say nothing.]
    ~ tf_choice = "nothing"
    // Yair waits, then looks back at his bread.
    -> DONE

=== tf_expose ===
// The market, crowded. The player stands on a stall and shouts.
"Avtalion writes twenty and collects thirty-two! Ask his own son! Ask to see the ledger!" #speaker:player #tone:shouting, furious
// The crowd turns. Yair stands frozen at the edge of it.
"Is it true? Boy, is it true?" #speaker:townsman #tone:demanding
"...It's true." #speaker:yair #whisper #tone:whisper, shaking
// The crowd surges toward the booth. Yair walks away.
* [Go after Yair.]
    "Leave me alone. Please. Just... please." #speaker:yair #tone:shaking, not turning around
* [Stay with the crowd.]
    "To the booth! Get the scrolls!" #speaker:townsman #tone:roaring
- -> DONE

=== tf_blackmail ===
// Avtalion's house. The player stands before Avtalion himself.
"Your son told me how you keep your accounts. Twenty becomes thirty-two." #speaker:player #tone:cold, steady
"Give us back the boat, or the whole town hears it." #speaker:player #tone:threatening
// A long pause.
"...Take the boat. And get out of my house." #speaker:avtalion #tone:icy, controlled rage
// Days later, at the booth. Yair won't look at the player.
"You only ever sat with me to get that out of me." #speaker:yair #tone:flat, hurt
* ["That's not true."]
    "That's not true." #speaker:player #tone:quiet
    "Then why did you go to him, and not come to me first?" #speaker:yair #tone:hurt, steady
* ["You're right to be angry."]
    "You're right to be angry." #speaker:player #tone:low
    "I'm not angry. I'm just stupid. I thought someone sat because they wanted to." #speaker:yair #tone:hollow
* [Say nothing.]
- -> DONE

=== tf_fix ===
// Night after night, by a shuttered lamp in the records room at Avtalion's storehouse, where the ledger is kept at night. Yair reads the columns, and the player keeps watch.
{shuffle:
- "Twenty, not thirty-two. Fifteen, not twenty-four. He doesn't even change the same amount." #speaker:yair #whisper #tone:bitter, working
- "Footsteps. Lamp out. ...Gone. Keep going." #speaker:player #whisper #tone:tense
- "Do you know, this is the first time I've done something with the numbers that I'm proud of." #speaker:yair #whisper #tone:quiet, surprised at himself
}
-> DONE

=== tf_fix_done ===
// The last column.
"Done. Your father's debt says twenty again. In my hand, and nobody can tell." #speaker:yair #tone:exhausted, proud
"You're a good friend, Yair." #speaker:player #tone:warm
"...I am, aren't I? I didn't know that." #speaker:yair #tone:surprised, smiling for once
-> DONE
