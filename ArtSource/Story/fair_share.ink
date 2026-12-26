// ACT 2 ROAD JOB (law road): FAIR SHARE
// Starts at the shore at evening, when Yair finds the player.
// Uses player_name.
VAR fs_proof = ""
// The game says which of the three is shouted.
VAR fs_line = 0
=== fs_yair ===
// Yair, out of breath, with a wax tablet under his arm.
"Your boat. My father's crew. They land eleven baskets and write down eight." #speaker:yair #tone:low, excited, nervous
"The other three go to a buyer on the far side of the reeds. At night. Every night." #speaker:yair #tone:urgent
~ add_clue("fs_baskets", "Yair: Avtalion's crew on our boat lands eleven baskets and writes down eight. The other three go to a buyer past the reeds at night.")
-> fs_yair_talk
= fs_yair_talk
* ["They're stealing from your father?"]
"They're stealing from your father?" #speaker:player #tone:surprised, grim
"They're stealing from you. He's stealing from you. Everyone's stealing from you. I just count it." #speaker:yair #tone:wry, miserable
    -> fs_yair_talk
* ["How do you know?"]
"How do you know?" #speaker:player #tone:careful
"I stood on the jetty and counted baskets, like a fool. Nobody looks at me. It's useful sometimes." #speaker:yair #tone:dry
    -> fs_yair_talk
* ["What good does it do us?"]
"What good does it do us?" #speaker:player #tone:practical
"If the elders see Avtalion's own crew cheating him on your boat, they'll ask whose boat it ought to be." #speaker:yair #tone:hopeful
    -> fs_yair_talk
+ ["Tonight, then."]
"Tonight, then." #speaker:player #tone:decided
"Tonight. I'll be on the shore. Somewhere I can't be stabbed." #speaker:yair #tone:nervous humor
-> DONE
=== fs_watch ===
// Night in the reeds. The player watches from a borrowed skiff. The family's boat slides in without a lamp. Another boat waits.
"Three baskets. Quick." #speaker:pashhur #whisper #tone:low
"Same price as last week?" #speaker:mattan #whisper #tone:low
"Same price. And same silence." #speaker:pashhur #whisper #tone:flat
-> DONE
=== fs_fight ===
// The player rows in. The crew sees him.
"Who's that? Get him off us!" #speaker:pashhur #tone:shouting
// A fight between two boats in the dark: oars, gaffs, fists. The buyer's boat flees.
-> DONE
=== fs_shout ===
{ fs_line:
- 0: "That's my father's boat! Get off it!" #speaker:player #tone:yelling
- 1: "Over the side with him!" #speaker:pashhur #tone:roaring
- 2: "Grab the baskets! Grab the proof!" #speaker:player #tone:shouting
}
-> DONE
=== fs_after ===
// The fight is over. One crewman sits in the bottom of the family boat, holding a bleeding nose, with three full baskets beside him.
"All right! All right. Three a night. We split it. The steward never counts." #speaker:pashhur #tone:sullen, defeated
~ add_clue("fs_confess", "A crewman on our boat confessed: they hold back three baskets a night and split the money. The steward never counts.")
* ["You'll say that to the elders."]
"You'll say that to the elders." #speaker:player #tone:hard
    ~ fs_proof = "elders"
"To the elders? ...If I don't, you'll say it for me. Fine." #speaker:pashhur #tone:resigned
* ["You'll say that to Avtalion. Tomorrow. With me there."]
"You'll say that to Avtalion. Tomorrow. With me there." #speaker:player #tone:cold
    ~ fs_proof = "avtalion"
"He'll skin me." #speaker:pashhur #tone:frightened
"Then he'll be short a crew, and his boat will need a fisherman." #speaker:player #tone:flat
* [Take the baskets and let him swim for it.]
    ~ fs_proof = "baskets"
// The crewman goes over the side. The player keeps the baskets, and the story.
* [Take nothing. Let him go.]
    ~ fs_proof = "none"
"...Why?" #speaker:pashhur #tone:confused
"Because I know now. That's enough." #speaker:player #tone:quiet
- // On the shore, Yair waits with his knees drawn up.
"Did it work? You're bleeding. Did it work?" #speaker:yair #tone:anxious
-> END
