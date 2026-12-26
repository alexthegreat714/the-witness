// ANYTIME SIDE QUEST (around the lake): BURY THE HATCHET (companion)
// Starts at the Capernaum harbor, when Pinhas, Gaddi's little brother from Neck and Neck, comes looking for the player.
// Bethsaida is in Philip's territory, across the Jordan inlet. Uses ns_shared_springs and ns_threw_race.
VAR bh_way = ""

=== bh_pinhas ===
// Pinhas, out of breath and soaked to the knees. He waded the inlet.
"They took Gaddi. Philip's toll men. At the border post on the inlet." #speaker:pinhas #tone:frightened, breathless
"He was carrying grain. Ours! From our own field! They say it's smuggling because he was taking it to sell in Capernaum." #speaker:pinhas #tone:indignant, close to tears
-> bh_pinhas_talk

= bh_pinhas_talk
* ["Why did you come to me?"]
    "Why did you come to me?" #speaker:player #tone:gentle
    {
    - ns_shared_springs:
        "Because you shared the springs. Gaddi says you're the only one in Capernaum with sense." #speaker:pinhas #tone:earnest
    - ns_threw_race:
        "Because of the race. Gaddi knows you let us win. He's never said it, but he knows." #speaker:pinhas #tone:quiet
    - else:
        "Because Gaddi says you're the only one in Capernaum who rows like a man from Bethsaida." #speaker:pinhas #tone:earnest
    }
    -> bh_pinhas_talk
* ["What will they do to him?"]
    "What will they do to him?" #speaker:player #tone:low
    "Take the grain. Take the boat. Keep him till someone pays a fine we can't pay." #speaker:pinhas #tone:hollow
    -> bh_pinhas_talk
* ["How's your father?"]
    "How's your father?" #speaker:player #tone:soft
    "Worse. That's why Gaddi went. Capernaum pays more for grain this summer." #speaker:pinhas #tone:small
    -> bh_pinhas_talk
+ ["Show me the border post."]
    "Show me the border post." #speaker:player #tone:decided
    "Now? Right now?" #speaker:pinhas #tone:hopeful, scrambling up
    -> DONE

=== bh_post ===
// The toll post on the Bethsaida side of the inlet. A mud-brick hut, a pen, and Gaddi sitting in it with his wrists tied. A toll officer sits in the shade.
"Grain, going out of the tetrarch Philip's land without his share paid. That's smuggling, fisherman. Whose side of the water are you from?" #speaker:philotas #tone:bored, official
"Don't. Don't waste your breath on him." #speaker:gaddi #tone:tired, proud, from the pen
-> bh_post_talk

= bh_post_talk
* ["It's grain from his own field. Since when is a man taxed for feeding his family?"]
    "It's grain from his own field. Since when is a man taxed for feeding his family?" #speaker:player #tone:reasonable
    "Since he loaded it on a boat pointed at Capernaum." #speaker:philotas #tone:dry
    -> bh_post_talk
* ["How much is the fine?"]
    "How much is the fine?" #speaker:player #tone:practical
    "Six denarii, and the grain's forfeit. Or the boat, if he can't pay." #speaker:philotas #tone:flat
    -> bh_post_talk
* ["Gaddi. Are you all right?"]
    "Gaddi. Are you all right?" #speaker:player #tone:quiet
    "My pride's bruised. The rest of me's just tied up." #speaker:gaddi #tone:dry
    -> bh_post_talk
+ {purse >= 96} ["Six denarii. Here."]
    "Six denarii. Here." #speaker:player #tone:resigned
    ~ bh_way = "paid"
    "...Generous, for a Capernaum man. Untie him. The grain stays." #speaker:philotas #tone:surprised, pocketing it
    -> bh_free
+ ["He was taking it to his sick father, not to market. Ask anyone in Bethsaida."]
    "He was taking it to his sick father, not to market. Ask anyone in Bethsaida." #speaker:player #tone:steady
    ~ bh_way = "argued"
    "His father lives in Bethsaida. The boat was pointed at Capernaum." #speaker:philotas #tone:unconvinced
    "His father's in Capernaum, with the physician. That's why the boat was pointed there." #speaker:player #tone:calm, lying
    "...Fine. Take him. And the grain. And don't let me see either of you again." #speaker:philotas #tone:irritated, waving a hand
    -> bh_free
+ [Come back after dark.]
    ~ bh_way = "sprung"
    -> DONE

=== bh_night ===
// Night. The player cuts Gaddi out of the pen while the officer sleeps in the hut.
"Took your time." #speaker:gaddi #whisper #tone:dry, relieved
"The boat. Quick. Before he wakes." #speaker:player #whisper #tone:urgent
// A lamp in the hut. A shout.
"The smuggler! The smuggler's loose!" #speaker:philotas #tone:shouting
-> bh_chase

=== bh_free ===
// Gaddi rubs his wrists.
"I owe you. I hate owing Capernaum anything." #speaker:gaddi #tone:grudging, grinning
-> DONE

=== bh_chase ===
// Philip's patrol boat comes out of the reeds. The two of them row for the Capernaum side, together.
"Pull! Together, like the race!" #speaker:gaddi #tone:shouting, laughing
"They're gaining! Pull, Capernaum!" #speaker:gaddi #tone:yelling
"Into the shallows! Their boat draws too deep!" #speaker:player #tone:shouting
-> DONE

=== bh_shore ===
// The Capernaum shore, past the border. The patrol boat turns back. Gaddi lies in the bottom of the boat, laughing at the sky.
"Two towns, two tetrarchs, one stupid fisherman from each. Ha!" #speaker:gaddi #tone:laughing, breathless
"Pinhas and Abba will be all right a while. And I've nothing to do but owe you." #speaker:gaddi #tone:wry
* ["Then come with me. I could use a man who rows like that."]
    "Then come with me. I could use a man who rows like that." #speaker:player #tone:warm
    "With a Capernaum boy? Bethsaida will never let me hear the end of it." #speaker:gaddi #tone:grinning
    "...All right. Someone has to keep you out of trouble." #speaker:gaddi #tone:decided
* ["Go home. Your family needs you."]
    "Go home. Your family needs you." #speaker:player #tone:kind
    "They need grain more than me. And you're better at getting it than I am. I'm coming." #speaker:gaddi #tone:stubborn, cheerful
* [Offer him your hand.]
    // Gaddi takes it, and pulls himself up.
    "Fine. I'm yours till the debt's paid. Which will be never, the way you get into trouble." #speaker:gaddi #tone:dry, warm
- -> END
