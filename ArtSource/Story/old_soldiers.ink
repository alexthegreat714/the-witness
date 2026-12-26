// ANYTIME SIDE QUEST: OLD SOLDIERS (teacher: sword, plus unique gear)
// Starts at the harbor, when three drunk fishermen are beating an old foreigner.
VAR os_sword_way = ""

=== os_brawl ===
// Three young fishermen kick an old drunk on the sand.
"Gentile dog! Herod's dog!" #speaker:jakim #tone:drunk, vicious
* ["Enough! He's an old man!"]
    "Enough! He's an old man!" #speaker:player #tone:shouting, stepping in
* ["Three of you, and one old drunk. Very brave."]
    "Three of you, and one old drunk. Very brave." #speaker:player #tone:contemptuous
* [Pull the nearest one off him.]
- "Stay out of it, Hanan's boy." #speaker:jakim #tone:threatening
// A short fight. The fishermen stagger off.
-> DONE

=== os_sober ===
// The next morning. The old man sits by the player's fire with a cup of water, shaking.
"Dizas. Thracian. Twenty years in Herod's guard. The old king, not this fox of a son." #speaker:dizas #tone:gravelly, accented, proud
"I carried his bier at the funeral. They gave us bread and a coin and told us to go anywhere but home." #speaker:dizas #tone:bitter, quiet
"You fight like a farmer, boy. Brave. But a farmer." #speaker:dizas #tone:dry, almost fond
-> os_sober_talk

= os_sober_talk
* ["Why were they beating you?"]
    "Why were they beating you?" #speaker:player #tone:curious
    "I was drunk, and Thracian, and I said the old king was a better man than his sons. Two of the three are true." #speaker:dizas #tone:wry
    -> os_sober_talk
* ["What was Herod like?"]
    "What was Herod like?" #speaker:player #tone:interested
    "Clever. Frightened. Cruel when he was frightened, and he was always frightened." #speaker:dizas #tone:slow, remembering
    -> os_sober_talk
* ["Why didn't you go home?"]
    "Why didn't you go home?" #speaker:player #tone:gentle
    "Home is forty years and a sea away. My mother is dust. My brothers wouldn't know my face." #speaker:dizas #tone:flat, then quiet
    -> os_sober_talk
+ [Hand him some bread.]
    // Dizas looks at the bread a long time before he takes it.
    "...Thank you." #speaker:dizas #tone:rough, quiet
    -> DONE

=== os_sword ===
"I had a sword once. A good one. A Thracian blade, curved like a moon." #speaker:dizas #tone:wistful
"I pawned it to Ishmael of Chorazin, ten years ago, for wine. He keeps it in his strongbox like a trophy." #speaker:dizas #tone:ashamed
"Get it back, and I'll teach you to use it. Properly." #speaker:dizas #tone:serious, sober now
* ["Why did you pawn it?"]
    "Why did you pawn it?" #speaker:player #tone:quiet
    "Because I was thirsty, and it was there. That's all the reason a drunk ever needs." #speaker:dizas #tone:ashamed, honest
* ["What's in it for me?"]
    "What's in it for me?" #speaker:player #tone:blunt
    "A blade. And a man who knows how to use one, before he forgets." #speaker:dizas #tone:dry
* ["I'll get it back."]
    "I'll get it back." #speaker:player #tone:steady
    "Hm. Don't drink with Ishmael. He waters his wine and never his prices." #speaker:dizas #tone:gruff, pleased
- -> DONE

=== os_ishmael ===
// Market day. Ishmael of Chorazin sits under an awning with a ledger and a guard.
"The Thracian's sword? Ah, yes. A beautiful thing. Not for sale." #speaker:ishmael #tone:smooth, amused
"Unless you'd like to borrow against it. My terms are very reasonable." #speaker:ishmael #tone:oily, smiling
-> os_ishmael_talk

= os_ishmael_talk
* ["How much did you give Dizas for it?"]
    "How much did you give Dizas for it?" #speaker:player #tone:flat
    "Three denarii. And I've kept it oiled for ten years. Oil isn't free." #speaker:ishmael #tone:innocent
    -> os_ishmael_talk
* ["Why keep it, if you won't sell it?"]
    "Why keep it, if you won't sell it?" #speaker:player #tone:curious
    "A sword from Herod's own guard. Men come to my stall just to look at it. Then they borrow." #speaker:ishmael #tone:pleased with himself
    -> os_ishmael_talk
+ ["Then I'll play you for it. Knucklebones."]
    "Then I'll play you for it. Knucklebones." #speaker:player #tone:challenging
    ~ os_sword_way = "dice"
    "A gambler! Fine. Your purse against the sword. Three throws." #speaker:ishmael #tone:delighted, greedy
    -> DONE
+ {purse >= 144} ["Name your price."]
    "Name your price." #speaker:player #tone:flat
    ~ os_sword_way = "bought"
    "Twelve denarii. For you, eleven." #speaker:ishmael #tone:pleased with himself
    -> os_ishmael_haggle
+ [Leave, and come back for his strongbox at night.]
    ~ os_sword_way = "stolen"
    "Good day, then." #speaker:ishmael #tone:mild, watching him go
    -> DONE

= os_ishmael_haggle
* ["Eleven? You paid three."]
    "Eleven? You paid three." #speaker:player #tone:hard
    "...Nine. And you never tell anyone I said nine." #speaker:ishmael #tone:sour
* {purse >= 176} [Pay him.]
    "A pleasure. Come borrow anytime." #speaker:ishmael #tone:beaming
- -> DONE

=== os_training ===
// Dizas trains the player on the shore at dawn.
{shuffle:
- "Feet! Watch your feet, not my blade!" #speaker:dizas #tone:barking
- "Again. Slower. Speed comes after." #speaker:dizas #tone:patient, stern
- "Better. A farmer with a little sense." #speaker:dizas #tone:grudging, pleased
- "Don't swing at a man. Cut through where he'll be." #speaker:dizas #tone:teaching, intent
- "You're breathing like a bellows. A tired man is a dead man. Again." #speaker:dizas #tone:gruff
- "Ha! Good. Good! Don't let it go to your head." #speaker:dizas #tone:delighted despite himself
}
-> DONE

=== os_gift ===
// The last morning. Dizas holds out the sword.
"It's yours. I'm too old to carry it, and too stubborn to sell it again." #speaker:dizas #tone:gruff, moved
"Use it only when you have to. And when you have to, don't hesitate." #speaker:dizas #tone:serious, quiet
* ["I'll take care of it."]
    "I'll take care of it." #speaker:player #tone:sincere
    "Take care of yourself. The sword's had enough care." #speaker:dizas #tone:dry, warm
* ["Keep it, Dizas. It's yours."]
    "Keep it, Dizas. It's yours." #speaker:player #tone:gentle
    "Then I'll leave it to you when I die. Same thing, only slower. Take it." #speaker:dizas #tone:gruff, pushing it into his hands
* [Take it, and bow your head.]
    // Dizas straightens, the way a soldier does, and nods once.
- -> DONE
