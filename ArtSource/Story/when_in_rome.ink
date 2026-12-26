// ANYTIME SIDE QUEST (around the lake): WHEN IN ROME (teacher: knife)
// Starts in Capernaum, when a Jewish trader begs the player to fetch his son back from Hippos.
VAR wir_way = ""

=== wir_start ===
// Matthan, a cloth trader, in his shop with the shutters half closed.
"My son Bani is in Hippos. Gambling with Greek boys at their gymnasium. He owes them twelve denarii, and they won't let him leave until he pays." #speaker:matthan #tone:ashamed, frantic
"I can't go. A man like me, in a place like that? They'd laugh me out of the gate." #speaker:matthan #tone:bitter
-> wir_start_talk

= wir_start_talk
* ["How did he end up there?"]
    "How did he end up there?" #speaker:player #tone:curious
    "He sells my cloth there. Sold. Then he started watching them wrestle, and then he started betting on it." #speaker:matthan #tone:miserable
    -> wir_start_talk
* ["Twelve denarii. Do you have it?"]
    "Twelve denarii. Do you have it?" #speaker:player #tone:practical
    "Eight. That's all of it. Take it. Bring him home." #speaker:matthan #tone:desperate, pressing a purse on him
    -> wir_start_talk
+ ["I'll bring him back."]
    "I'll bring him back." #speaker:player #tone:steady
    "Adonai bless you. And don't eat anything they give you." #speaker:matthan #tone:fervent, worried
    -> DONE

=== wir_hippos ===
// Hippos, the Greek city on its hill across the lake. Statues, a temple, pork on a spit in the market. A Syrian caravan guard, Zabdas, leans by the gate and watches the player stare.
"First time in a Greek city, fisherman? Close your mouth. They'll put something in it." #speaker:zabdas #tone:amused, accented
-> wir_hippos_talk

= wir_hippos_talk
* ["Where's the gymnasium?"]
    "Where's the gymnasium?" #speaker:player #tone:wary
    "Follow the noise and the smell of oil. What do you want with it? You're not built for wrestling naked." #speaker:zabdas #tone:dry
    -> wir_hippos_talk
* ["Who are you?"]
    "Who are you?" #speaker:player #tone:direct
    "Zabdas. From Palmyra. I guard caravans and drink between them. Today I drink." #speaker:zabdas #tone:easy
    -> wir_hippos_talk
* ["Why are you helping me?"]
    "Why are you helping me?" #speaker:player #tone:suspicious
    "I'm not. I'm watching. A Jew in Hippos is better than a puppet show." #speaker:zabdas #tone:grinning
    -> wir_hippos_talk
+ [Go to the gymnasium.]
    "...I'll come and watch the show closer. Walk." #speaker:zabdas #tone:amused, pushing off the wall
    -> DONE

=== wir_gym ===
// The gymnasium courtyard. Young Greeks oiling themselves and laughing. Bani, a thin Jewish boy, sits against a wall with a black eye.
"Look, Kleon, another one! Do they come in pairs, like the animals on the ark?" #speaker:glaukos #tone:mocking
"He owes us twelve. You're paying? Or are you here to say prayers at us?" #speaker:kleon #tone:lazy, contemptuous
-> wir_gym_talk

= wir_gym_talk
* ["Bani. Are you all right?"]
    "Bani. Are you all right?" #speaker:player #tone:low
    "I want to go home. I just want to go home." #speaker:bani #whisper #tone:ashamed, whispering
    -> wir_gym_talk
* ["How does a man owe twelve denarii on a wrestling bet?"]
    "How does a man owe twelve denarii on a wrestling bet?" #speaker:player #tone:dry
    "By betting on the wrong wrestler. Every time. It's a gift." #speaker:kleon #tone:amused
    -> wir_gym_talk
+ ["Eight denarii. That's what there is."]
    "Eight denarii. That's what there is." #speaker:player #tone:flat
    ~ wir_way = "paid"
    "Eight is not twelve. But eight is more than a Jew's prayers. Take him." #speaker:kleon #tone:bored, counting it
    -> wir_leave
+ ["One throw of the dice. Double or nothing."]
    "One throw of the dice. Double or nothing." #speaker:player #tone:cool
    ~ wir_way = "dice"
    "By the gods! A Jew who gambles! Bring the bones!" #speaker:kleon #tone:delighted
    -> DONE
+ [Take Bani by the arm and walk out.]
    ~ wir_way = "walked"
    "Hey! Hey! Stop them!" #speaker:kleon #tone:outraged
    // Three of them step in front of the gate. Zabdas, behind them, sighs and puts down his cup.
    -> wir_fight

=== wir_fight ===
// A brawl in the gymnasium courtyard. Zabdas wades in on the player's side, with a knife he never quite uses.
"Elbows, fisherman! Use your elbows! You've got two!" #speaker:zabdas #tone:shouting, enjoying himself
-> wir_leave

=== wir_leave ===
// The road down from Hippos. Bani walks between them, holding his ribs.
"Your father's eaten nothing since you left." #speaker:player #tone:quiet, to Bani
"...I know. I know." #speaker:bani #tone:ashamed
"You can fight a bit, fisherman. Badly. Want to learn to do it well?" #speaker:zabdas #tone:offhand
* ["You'd teach me?"]
    "You'd teach me?" #speaker:player #tone:surprised
    "When my caravan comes through Capernaum. For wine. Good wine, not your fishermen's vinegar." #speaker:zabdas #tone:grinning
* ["Why would you?"]
    "Why would you?" #speaker:player #tone:wary
    "Because you walked into Hippos for a boy who isn't yours. That's either stupid or good, and I want to find out which." #speaker:zabdas #tone:plain
* [Nod.]
    "Good. Bring wine." #speaker:zabdas #tone:pleased
- -> END
