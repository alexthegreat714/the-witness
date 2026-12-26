// ACT 2 SIDE QUEST: SECOND WIND (the wrestling ring, again)
// Continues Hold Your Ground. Starts at the harbor ring, when the soldier from the garrison comes back with Dositheos's men.
// Uses hy_threw and hy_walked. Sets sw_warned (declared in A Knock at the Door) if the player throws the final bout.
=== sw_return ===
// Evening. The ring. The garrison soldier from last year is back, with four of Dositheos's men, drinking.
{
- hy_threw:
"The fisherman who knows when to fall down. Nahum says you're good for business." #speaker:ring_soldier #tone:smug, friendly
- hy_walked:
"The fisherman who walks out of rings. Going to stay in this one?" #speaker:ring_soldier #tone:mocking
- else:
"The fisherman. I've been waiting a year to put you on your back." #speaker:ring_soldier #tone:grinning, dangerous
}
"Matches every night this week. Wagers. Dositheos's men like a wager, and they pay in silver." #speaker:nahum #tone:greedy, delighted
-> sw_return_talk
= sw_return_talk
* ["What are Dositheos's men doing in Capernaum?"]
"What are Dositheos's men doing in Capernaum?" #speaker:player #tone:casual
"Drinking, mostly. And writing things down." #speaker:ring_soldier #tone:dry
    -> sw_return_talk
* ["Still sore about last year?"]
"Still sore about last year?" #speaker:player #tone:teasing
    {hy_threw:
"Sore? I won." #speaker:ring_soldier #tone:smug
    - else:
"Every morning. Every single morning." #speaker:ring_soldier #tone:sour, half laughing
    }
    -> sw_return_talk
+ [Step into the ring.]
"That's the spirit! Bets, bets!" #speaker:nahum #tone:shouting
    -> DONE
=== sw_bout_talk ===
// Between bouts. Dositheos's men drink and talk, and don't notice who's listening.
{stopping:
- "The east end next. The carter. Then we see who runs." #speaker:straton #tone:drunk, loud
- "Two more weeks of this dust, and then back to Tiberias, thank the gods." #speaker:straton #tone:sour
- "The wine merchant pays for everything. Funny, for a wine merchant." #speaker:straton #tone:laughing
}
~ add_clue("sw_talk", "Dositheos's men, drinking at the ring: they're going through the east end next. \"The carter.\" And \"the wine merchant pays for everything.\"")
-> DONE
=== sw_final ===
// The last night. The whole harbor around the ring. The player has the soldier off balance.
"Put him down! Put him down!" #speaker:fisherman #tone:roaring
* [Put him on his back.]
    -> sw_win
* [Let him take you down.]
    ~ sw_warned = true
-> sw_throw
* [Let go and step out of the ring.]
"Again? He walks out again?" #speaker:nahum #tone:anguished
"Bets are off! Everyone gets their coin back!" #speaker:yoram #tone:booming, delighted
    -> END
=== sw_win ===
// The soldier hits the sand. The harbor roars. Dositheos's men stop laughing.
"On my back. In front of all of them." #speaker:ring_soldier #tone:spitting sand, cold
"I'll remember your face." #speaker:ring_soldier #tone:quiet, not joking
-> END
=== sw_throw ===
// The player goes down. The soldier stands over him, breathing hard. Then he offers a hand.
"...You let me have that." #speaker:ring_soldier #tone:low, surprised
* [Take his hand.]
"I don't forget a thing like that. Remember I said so." #speaker:ring_soldier #tone:quiet, gruff
* ["You were better tonight."]
"You were better tonight." #speaker:player #tone:easy
"Liar. But a decent one." #speaker:ring_soldier #tone:half smiling
- -> END
