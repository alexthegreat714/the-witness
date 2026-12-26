// ANYTIME SIDE QUEST: HOLD YOUR GROUND (wrestling)
// Starts at the wrestling ring on the harbor sand, in the evening.
VAR hy_threw = false
VAR hy_walked = false

=== hy_start ===
// A ring scratched in the sand. Fishermen wrestle for coins while the harbor watches and bets.
"New blood! Step in, fisher boy. Put a man on his back and the coin's yours." #speaker:nahum #tone:loud, showman
"Three throws to win. No biting, no eyes, no knees where it hurts." #speaker:nahum #tone:rattling off the rules
-> hy_start_talk

= hy_start_talk
* ["What's the coin?"]
    "What's the coin?" #speaker:player #tone:interested
    "An issar a bout to start. Win enough and the crowd throws more. Lose, and you buy me a cup." #speaker:nahum #tone:grinning
    -> hy_start_talk
* ["Who's the best here?"]
    "Who's the best here?" #speaker:player #tone:curious
    "Big Yoram. Hands like stone anchors. He once threw a man into the lake. Not on purpose." #speaker:nahum #tone:proud, pointing
    "Mostly not on purpose." #speaker:yoram #tone:deep, cheerful
    -> hy_start_talk
* ["And what do you get out of it?"]
    "And what do you get out of it?" #speaker:player #tone:knowing
    "Me? A small share. For the sand. Sand isn't free, boy." #speaker:nahum #tone:innocent, spreading his hands
    -> hy_start_talk
+ [Step into the ring.]
    "That's the spirit! Make room, make room!" #speaker:nahum #tone:delighted, shoving the crowd back
    -> DONE
+ ["Maybe another night."]
    "Maybe another night." #speaker:player #tone:easy
    "The sand will wait. So will Yoram." #speaker:nahum #tone:cheerful
    -> DONE

=== hy_bout_win ===
{shuffle:
- "He's down! The fisher boy takes it!" #speaker:nahum #tone:shouting to the crowd
- "Another one on his back! Who's next?" #speaker:nahum #tone:delighted
- "Did you see that? Did you see that?" #speaker:nahum #tone:ecstatic
}
-> DONE

=== hy_bout_lose ===
{shuffle:
- "Down he goes! Better luck tomorrow, boy." #speaker:nahum #tone:cheerful, mocking
- "Sand in the mouth! That's how you learn." #speaker:nahum #tone:laughing
- "Get up, get up! Your mother's watching!" #speaker:nahum #tone:teasing
}
-> DONE

=== hy_challenge ===
// After the player beats the best of the harbor, a soldier from the garrison pushes through the crowd.
"I've watched you throw fishermen all week. Let's see you throw a soldier." #speaker:ring_soldier #tone:bored, contemptuous
"A soldier! Now that's a fight! Bets, bets! Get your bets in!" #speaker:nahum #tone:ecstatic, working the crowd
"Tomorrow night. Don't run off to your mother." #speaker:ring_soldier #tone:sneering
* ["Tomorrow, then."]
    "Tomorrow, then." #speaker:player #tone:steady
* ["My mother would throw you too."]
    "My mother would throw you too." #speaker:player #tone:dry
    // The crowd roars. The soldier's face goes red.
    "We'll see who's laughing tomorrow." #speaker:ring_soldier #tone:stiff, angry
* [Say nothing. Hold his stare.]
    // The soldier looks away first.
- -> DONE

=== hy_offer ===
// Later that night, Nahum finds the player alone on the shore.
"Listen. The whole harbor is betting on you tomorrow. Every fisherman with a quadrans." #speaker:nahum #tone:low, friendly, confiding
"So I'm betting on the soldier. And you're going down in the second throw. Ten denarii, in your hand." #speaker:nahum #tone:smooth, smiling
"Ten denarii. Think what that does for your sister." #speaker:nahum #tone:soft, persuasive
-> hy_offer_talk

= hy_offer_talk
* ["What if I win anyway?"]
    "What if I win anyway?" #speaker:player #tone:testing
    "Then I'm a poorer man, and you're a richer fool. For one night." #speaker:nahum #tone:pleasant, eyes cold
    -> hy_offer_talk
* ["Make it fifteen."]
    "Make it fifteen." #speaker:player #tone:flat
    "Twelve. And you never heard it from me." #speaker:nahum #tone:amused, impressed
    -> hy_offer_talk
* ["Does the soldier know?"]
    "Does the soldier know?" #speaker:player #tone:curious
    "Him? He thinks he's the best wrestler in Galilee. Let him." #speaker:nahum #tone:laughing softly
    -> hy_offer_talk
+ ["I'll think about it."]
    "I'll think about it." #speaker:player #tone:noncommittal
    "Think fast. The fight's tomorrow." #speaker:nahum #tone:pleasant
    -> DONE
+ ["Find someone else to cheat."]
    "Find someone else to cheat." #speaker:player #tone:cold
    "There's nobody else. That's why I'm asking you." #speaker:nahum #tone:shrugging, still smiling
    -> DONE

=== hy_final ===
// The fight. The whole harbor is packed around the ring. In the second throw, the player has the soldier off balance.
"Now! Put him down!" #speaker:fisherman #tone:screaming from the crowd
* [Put him on his back.]
    -> hy_end_win
* [Let him take you down.]
    ~ hy_threw = true
    -> hy_end_throw
* [Let go and step out of the ring.]
    ~ hy_walked = true
    -> hy_end_walk

=== hy_end_win ===
// The soldier hits the sand. The harbor explodes.
"He did it! He put the soldier down!" #speaker:fisherman #tone:wild, cheering
// The soldier gets up slowly, sand on his face, the crowd laughing at him.
"Lucky throw." #speaker:ring_soldier #tone:muttering, humiliated
* ["Want another?"]
    "Want another?" #speaker:player #tone:grinning
    "...Not tonight." #speaker:ring_soldier #tone:sour, brushing off sand
* [Offer him a hand up.]
    // The soldier stares at the hand. Then he takes it.
    "...You've got a grip on you, fisherman." #speaker:ring_soldier #tone:grudging
* ["It was."]
    "It was." #speaker:player #tone:easy, shrugging
    // The soldier blinks, not sure if he's being mocked.
- // Nahum pays out the harbor's winnings with a face like stone.
-> DONE

=== hy_end_throw ===
// The player goes down. A groan rolls around the harbor.
"No! Get up! Get up!" #speaker:fisherman #tone:despairing
"Soldiers win. Soldiers always win." #speaker:ring_soldier #tone:smug
// Later, in the dark, Nahum presses a purse into the player's hand.
"Pleasure doing business." #speaker:nahum #tone:low, warm
// Behind them, fishermen walk home with empty purses.
-> DONE

=== hy_end_walk ===
// The player lets go and walks out of the ring. The harbor goes silent.
"What... what's he doing?" #speaker:fisherman #tone:bewildered
"He left the ring! Nobody wins! The bets are off! Everyone gets their coin back!" #speaker:yoram #tone:booming, delighted
"No, no, wait, that's not, the rules don't..." #speaker:nahum #tone:sputtering
"Those are the rules. You said them yourself." #speaker:yoram #tone:cheerful, immovable
// The soldier stands alone in the ring, not sure if he won.
-> DONE
