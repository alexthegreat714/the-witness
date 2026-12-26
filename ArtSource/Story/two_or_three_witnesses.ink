// ACT 2 ROAD JOB (law road): TWO OR THREE WITNESSES
// Starts at Yoezer's courtyard. Abiud the rope-maker is held in Tiberias; the elders will vouch for him to the tetrarch's magistrate only if they're satisfied he wasn't on the ridge.
// Uses player_name.
VAR tw_witness_safe = true
VAR tw_vouched = false
VAR tw_knew_rope = false

=== tw_yoezer ===
"Abiud is in Tiberias. The magistrate will hear him in three days. If the elders vouch for him, he may come home." #speaker:yoezer #tone:grave
"If we don't, he won't." #speaker:yoezer #tone:quiet
-> tw_yoezer_talk

= tw_yoezer_talk
* ["Was he on the ridge?"]
    "Was he on the ridge?" #speaker:player #tone:direct
    "That's the question. He says he was in his yard all day, twisting rope. His rope was at the market the next morning, fresh. But rope can't testify. Someone has to have seen him." #speaker:yoezer #tone:patient
    ~ tw_knew_rope = true
    ~ add_clue("tw_rope", "Yoezer: Abiud says he was in his yard twisting rope the day of the convoy. His rope was at the market the next morning, fresh.")
    -> tw_yoezer_talk
* ["Why ask me?"]
    "Why ask me?" #speaker:player #tone:wary
    "Because half the town thinks you gave his name. A man with something to prove works hard." #speaker:yoezer #tone:dry, not unkind
    -> tw_yoezer_talk
* ["What happens to the elders if they vouch for a rebel?"]
    "What happens to the elders if they vouch for a rebel?" #speaker:player #tone:careful
    "Then we were fools, and the tetrarch remembers it. So be sure." #speaker:yoezer #tone:plain
    -> tw_yoezer_talk
+ ["I'll find someone who saw him."]
    "I'll find someone who saw him." #speaker:player #tone:determined
    -> DONE

=== tw_witness ===
// A boatwright's yard by the shore. Old Tobi, planing a plank, doesn't stop when the player asks.
"Abiud? I saw him. The whole day of the convoy, sitting in his yard with his rope, cursing his fingers." #speaker:tobi #tone:gruff, low
"I'm not saying it to the elders." #speaker:tobi #tone:flat
-> tw_witness_talk

= tw_witness_talk
* ["Why not?"]
    "Why not?" #speaker:player #tone:frustrated
    "Because men who say things to the elders get visits at night. I'm old. I like my nights quiet." #speaker:tobi #tone:dry, afraid
    -> tw_witness_talk
* ["Abiud has three children."]
    "Abiud has three children." #speaker:player #tone:quiet
    // The plane stops.
    "...I know how many children he has. I made the cradle for the last one." #speaker:tobi #tone:rough
    -> tw_witness_talk
* ["Who would visit you?"]
    "Who would visit you?" #speaker:player #tone:low
    "Whoever gave his name in the first place. They don't want him coming home to talk." #speaker:tobi #tone:grim
    -> tw_witness_talk
+ ["I'll stay with you tonight. Nobody gets through the door."]
    "I'll stay with you tonight. Nobody gets through the door." #speaker:player #tone:steady
    "...You? All night? Then you'll hear me snore. Fine. Fine." #speaker:tobi #tone:grudging
    -> DONE

=== tw_night ===
// Night at Tobi's house. Footsteps in the yard. Three men with clubs and covered faces.
"Old man! A word, old man!" #speaker:shobal #tone:low, menacing
* [Step out and meet them.]
    "He's got nothing to say to you. Go home." #speaker:player #tone:cold
    "The fisherman's boy. Ha. Of course." #speaker:shobal #tone:contemptuous
    // A fight in the dark yard.
* [Stay inside, and bar the door.]
    // They pound on the door, then try the shutters. The player has to hold the house until they give up, or until they break in.
* ["The elders know I'm here. So does the whole street."]
    "The elders know I'm here. So does the whole street." #speaker:player #tone:loud, for the neighbors
    // Lamps come on in the houses around. Faces at windows.
    "...Another night, old man." #speaker:shobal #tone:hissing, backing away
- -> DONE

=== tw_witness_hurt ===
// If the men get to Tobi.
~ tw_witness_safe = false
"My hand... they broke my hand..." #speaker:tobi #tone:pain, frightened
"I'll still say it. Adonai help me, I'll still say it. Get me there." #speaker:tobi #tone:shaking, stubborn
-> DONE

=== tw_hearing ===
// Morning. Yoezer's courtyard. Tobi stands before the elders.
"I saw Abiud in his yard the whole day of the convoy, twisting rope. I'll swear it." #speaker:tobi #tone:shaking, steady
"One witness. The Law asks for two." #speaker:elder #tone:cautious
// The player has to speak, with what he's learned.
* {tw_knew_rope} ["Abiud's rope was sold at the market the next morning. Fresh. A whole day's work. Ask any fisherman who bought it."]
    "Abiud's rope was sold at the market the next morning. Fresh. A whole day's work. Ask any fisherman who bought it." #speaker:player #tone:steady
    "...A day's rope doesn't twist itself. That's a second witness, of a kind." #speaker:yoezer #tone:thoughtful
    ~ tw_vouched = true
* ["Men came at night to stop this witness speaking. Innocent men don't need that done for them."]
    "Men came at night to stop this witness speaking. Innocent men don't need that done for them." #speaker:player #tone:quiet, hard
    "...That's true. Someone wanted Abiud guilty very badly." #speaker:yoezer #tone:grave
    ~ tw_vouched = true
* ["I know who gave his name. And it wasn't because he was on the ridge."]
    "I know who gave his name. And it wasn't because he was on the ridge." #speaker:player #tone:low
    "Then say it." #speaker:elder #tone:sharp
    "Not yet. Not until I can prove it." #speaker:player #tone:steady
    "Then it's worth nothing today." #speaker:elder #tone:flat
* [Say nothing.]
    "Is there anyone else?" #speaker:yoezer #tone:waiting
    // Nobody speaks.
- { tw_vouched:
    "We'll vouch for him. Adonai help us if we're wrong." #speaker:yoezer #tone:grave, decided
    -> END
- else:
    "One witness. We can't vouch on one." #speaker:yoezer #tone:heavy, sorry
    -> END
}
