// ANYTIME SIDE QUEST: NECK AND NECK (boat races)
// Starts at the harbor, when Bethsaida's crew lands to challenge Capernaum.
// The family's boat was taken in Mission 3, so the player races in Natan's late father's boat.
// Uses player_name. The game sets natan_hurt (from Many Hands).
VAR natan_hurt = false
VAR ns_threw_race = false
VAR ns_shared_springs = false

=== ns_challenge ===
// The harbor. A Bethsaida boat runs up on the shore. Gaddi, their best oarsman, jumps out.
"Capernaum! Is there anyone in this town who can still row, or did the tax men take your arms too?" #speaker:gaddi #tone:loud, grinning, showing off
"Ignore him. He says that every year." #speaker:natan #tone:amused, low
"Race us to the warm springs and back. Loser buys the wine." #speaker:gaddi #tone:cocky, cheerful
{ natan_hurt:
    "I can't pull an oar anymore. But my father's boat is just sitting there. Take it, {player_name}." #speaker:natan #tone:quiet, determined
- else:
    "My father's boat is just sitting there. You and me, {player_name}?" #speaker:natan #tone:eager
}
-> ns_challenge_talk

= ns_challenge_talk
* ["Who are you, anyway?"]
    "Who are you, anyway?" #speaker:player #tone:amused
    "Gaddi of Bethsaida. Best oar on the lake. Ask anyone in Bethsaida." #speaker:gaddi #tone:grandly
    "Ask anyone else and they'll say loudest oar." #speaker:natan #tone:dry
    -> ns_challenge_talk
* ["How many years has Bethsaida won?"]
    "How many years has Bethsaida won?" #speaker:player #tone:curious
    "Four." #speaker:natan #tone:sour
    "Five!" #speaker:gaddi #tone:delighted
    "The fifth one doesn't count. Your boat started before the shout." #speaker:natan #tone:indignant
    -> ns_challenge_talk
* ["To the springs and back? That's no distance."]
    "To the springs and back? That's no distance." #speaker:player #tone:cocky
    "Then you'll lose quickly." #speaker:gaddi #tone:grinning
    -> ns_challenge_talk
+ ["We'll race you."]
    "We'll race you." #speaker:player #tone:confident
    "Ha! Good. Don't cry when you lose." #speaker:gaddi #tone:delighted
* ["Make it two jugs of wine."]
    "Make it two jugs of wine." #speaker:player #tone:cocky, smiling
    "Two! Now he's talking!" #speaker:gaddi #tone:laughing, slapping his crew's shoulders
+ ["Not today."]
    "Not today." #speaker:player #tone:casual
    "Then I'll tell all Bethsaida that Capernaum is afraid of water!" #speaker:gaddi #tone:mock horror, loud
    -> END
- -> DONE

=== ns_race1_break ===
// Halfway back from the springs, the player's thole pin snaps and the oar flies loose.
"The pin! The pin snapped!" #speaker:player #tone:shocked, shouting
{ natan_hurt:
    "No, no, no! Grab the oar before it floats off!" #speaker:natan #tone:yelling from the shore, frantic
- else:
    "Grab the oar! Grab it before it floats off!" #speaker:natan #tone:frantic
}
"So long, Capernaum!" #speaker:gaddi #tone:triumphant, rowing past
-> DONE

=== ns_race1_after ===
// Back on the shore. Gaddi's crew is celebrating.
"Two jugs, I believe. Or one, if you were too scared to bet." #speaker:gaddi #tone:gloating, friendly
"Somebody cut our pin. Look at it." #speaker:natan #tone:angry, holding it up
// Gaddi takes the pin and turns it over.
"Nobody cut this. Look, it's cracked all the way through. It's been rotting in the bottom of the boat for a year." #speaker:gaddi #tone:serious, honest
"..." #speaker:natan #tone:embarrassed silence
"My father always said, check your pins before you check your nets." #speaker:gaddi #tone:quieter, not mocking
// He tosses the player a spare from his own boat.
"Here. Keep it. Next time I want to beat you properly." #speaker:gaddi #tone:generous, grinning again
* ["Thanks. You'll get it back."]
    "Thanks. You'll get it back." #speaker:player #tone:sincere
    "Bring it to the next race. Then we'll see." #speaker:gaddi #tone:friendly challenge
* ["Next time, you lose."]
    "Next time, you lose." #speaker:player #tone:competitive, smiling
    "That's the spirit!" #speaker:gaddi #tone:laughing
* ["You could have just laughed at us."]
    "You could have just laughed at us." #speaker:player #tone:surprised
    "I like winning. Not that way." #speaker:gaddi #tone:plain, honest
- -> DONE

=== ns_crew ===
// To win a real race, the boat needs a full crew. The player and Natan find rowers.
{ natan_hurt:
    "Two at the oars isn't enough. You need four, and a man at the steering oar. I'll steer from the shore with my mouth if I have to." #speaker:natan #tone:wry, determined
- else:
    "Two at the oars isn't enough. We need four, and someone at the steering oar." #speaker:natan #tone:thinking, planning
}
"Who do we know who can row and won't be drunk by the race?" #speaker:natan #tone:dry
* ["The young ones drying nets by the jetty. They're strong."]
    "The young ones drying nets by the jetty. They're strong." #speaker:player #tone:thinking
    "Strong and lazy. But they hate Bethsaida. That'll do." #speaker:natan #tone:grinning
* ["What about you? Can you still steer?"]
    "What about you? Can you still steer?" #speaker:player #tone:careful
    { natan_hurt:
        "From the stern, sitting down? ...Yes. Yes, I can." #speaker:natan #tone:surprised, moved
    - else:
        "Steer? I was going to row! ...Fine. Someone has to shout at you." #speaker:natan #tone:mock offended
    }
- -> DONE

=== ns_crew_ask ===
// The player asks a young fisherman on the shore. The game uses this for each rower he asks.
"Race Bethsaida? In Natan's father's old boat?" #speaker:ezer #tone:doubtful
* ["We lost because of a cracked pin, not because we're slow."]
    "We lost because of a cracked pin, not because we're slow." #speaker:player #tone:persuasive
    "...Fair. I saw the start. You were ahead." #speaker:ezer #tone:coming around
* ["If we win, you share in the fishing spot."]
    "If we win, you share in the fishing spot." #speaker:player #tone:businesslike
    "Now that's worth getting wet for." #speaker:ezer #tone:interested
* ["I'll mend your nets for a week."]
    "I'll mend your nets for a week." #speaker:player #tone:bargaining
    "A week? ...Done. And you do the big tear by the cork line." #speaker:ezer #tone:sly
* ["Gaddi says Capernaum can't row."]
    "Gaddi says Capernaum can't row." #speaker:player #tone:needling
    "Does he now." #speaker:ezer #tone:offended, rolling up his sleeves
- "I'm in." #speaker:ezer #tone:decided
-> DONE

=== ns_stakes ===
// The night before the final race, the elders of both towns set the stakes.
"The winner fishes the warm springs from now until the rains. The loser keeps to the open water." #speaker:elder #tone:formal, announcing
"Now it's a real race." #speaker:natan #tone:serious, excited
-> DONE

=== ns_brother ===
// Later that night. A small boy from Bethsaida finds the player mending the boat. It's Pinhas, Gaddi's little brother.
"You're the one racing my brother tomorrow." #speaker:pinhas #tone:small, serious
"I am. Did he send you to scare me?" #speaker:player #tone:amused, gentle
"No. Abba's sick. Gaddi feeds all of us now. If we lose the springs, there's no fish in the open water this season. Everyone knows that." #speaker:pinhas #tone:matter-of-fact, trying not to cry
"Please don't tell him I came." #speaker:pinhas #tone:pleading
* ["I won't tell him."]
    "I won't tell him." #speaker:player #tone:gentle
    "...Thank you." #speaker:pinhas #tone:small, relieved
* ["Why are you telling me this?"]
    "Why are you telling me this?" #speaker:player #tone:soft
    "Because you looked kind. At the first race. When you lost." #speaker:pinhas #tone:honest, shy
* [Say nothing.]
- // Pinhas runs off into the dark.
-> DONE

=== ns_final ===
// The final race. A squall comes over the hills halfway to the springs.
"Pull! Pull together! Together!" #speaker:natan #tone:shouting the stroke
"Wind! Off the hills!" #speaker:ezer #tone:alarmed, yelling
"Keep her bow to it! Don't lose the stroke!" #speaker:player #tone:yelling over the wind
// At the turn, the two boats are level. If the player's crew falls behind on the way back and loses, the game diverts to ns_end_lost.
// If they pull ahead, the choice below comes up.
"We've got them! We've got them, {player_name}!" #speaker:natan #tone:ecstatic, screaming over the wind
* ["Pull! Pull! Bring her home!"]
    "Pull! Pull! Bring her home!" #speaker:player #tone:fierce, all in
    -> ns_end_win
* [Say nothing. Just row.]
    -> ns_end_win
* ["Ease off. Let them through."]
    "Ease off. Let them through." #speaker:player #tone:low, hard to say
    ~ ns_threw_race = true
    "What? What are you doing?!" #speaker:natan #tone:disbelieving, furious
    -> ns_end_throw

=== ns_end_win ===
// Capernaum wins. The shore erupts.
"Capernaum! Capernaum!" #speaker:townsfolk #tone:cheering crowd
"You rowed well. You won it fair." #speaker:gaddi #tone:exhausted, hollow, sincere
// Gaddi walks off down the shore. Pinhas follows him without looking back.
"The springs are ours till the rains! Did you see their faces?" #speaker:natan #tone:overjoyed, laughing
* ["Did you see Gaddi's?"]
    "Did you see Gaddi's?" #speaker:player #tone:quiet
    "...Yes. I saw it." #speaker:natan #tone:sobering
* [Go after Gaddi.]
    -> ns_share
* [Celebrate with the crew.]
    "Wine! Two jugs, Bethsaida owes us two jugs!" #speaker:ezer #tone:shouting, laughing
- -> DONE

=== ns_share ===
// Down the shore. Gaddi is sitting on an upturned boat with Pinhas beside him.
"Come to gloat, Capernaum?" #speaker:gaddi #tone:tired, not angry
* ["Fish the springs with us. There's enough for both towns."]
    "Fish the springs with us. There's enough for both towns." #speaker:player #tone:sincere
    ~ ns_shared_springs = true
    "...You'd do that? After beating us?" #speaker:gaddi #tone:stunned
    "The elders won't like it." #speaker:gaddi #tone:wary
    "The elders don't row." #speaker:player #tone:dry
    "Ha! ...No. No, they don't." #speaker:gaddi #tone:laughing, wiping his eyes
* ["You rowed well. That's all."]
    "You rowed well. That's all." #speaker:player #tone:respectful
    "...So did you." #speaker:gaddi #tone:quiet
- -> DONE

=== ns_end_throw ===
// Bethsaida wins by half a length. Gaddi's crew collapses over their oars, laughing and crying.
"We had them! We had them and you stopped!" #speaker:ezer #tone:furious, out of breath
"I know." #speaker:player #tone:quiet, steady
// Gaddi looks across the water at the player for a long moment. He doesn't say anything. Then he nods.
"You'd better have a reason. A good one." #speaker:natan #tone:hurt, confused
* ["I'll tell you one day."]
    "I'll tell you one day." #speaker:player #tone:tired, closed
    "...Fine. One day." #speaker:natan #tone:still hurt, letting it go
* ["Gaddi's father is sick. Losing the springs would starve them."]
    "Gaddi's father is sick. Losing the springs would starve them." #speaker:player #tone:honest, quiet
    "...Why didn't you say?" #speaker:natan #tone:softening
    "Because you'd have argued." #speaker:player #tone:half smile
- -> DONE

=== ns_end_lost ===
// Bethsaida wins a fair race. Both crews are soaked and spent.
"Bethsaida! Bethsaida!" #speaker:townsfolk #tone:cheering crowd, from the Bethsaida boats
"We pulled everything we had. They were just better today." #speaker:natan #tone:exhausted, disappointed, honest
// Gaddi wades over and offers the player his hand.
"That was a race. A real one. You nearly had us in the wind." #speaker:gaddi #tone:out of breath, respectful
* ["You earned it."]
    "You earned it." #speaker:player #tone:tired, sincere
    "So did you. Come to Bethsaida sometime. The wine's on me." #speaker:gaddi #tone:warm, grinning
* ["Enjoy the springs while you have them."]
    "Enjoy the springs while you have them." #speaker:player #tone:sore, half joking
    "Ha! Until the rains, Capernaum. Until the rains." #speaker:gaddi #tone:laughing
- -> DONE
