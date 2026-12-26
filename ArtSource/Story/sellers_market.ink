// ACT 2 SIDE QUEST: SELLER'S MARKET (the grain dealer)
// Starts at Hilkiah's grain stall in the market.
VAR smk_choice = ""

=== smk_start ===
// The market. Five sacks on Hilkiah's stall and a crowd around them.
"A denarius for a measure of wheat? In the spring it was four issar!" #speaker:townswoman #tone:outraged
"The harvest failed, woman. That's the last of it. The price is what it is." #speaker:hilkiah #tone:smooth, regretful
~ add_clue("smk_last", "Hilkiah at the market: \"That's the last of it.\" Five sacks on his stall.")
// When the crowd thins, Hilkiah looks the player over.
"You've got a strong back. I need sacks carried. At night, so nobody gets jealous. Good pay." #speaker:hilkiah #tone:friendly, low
-> smk_start_talk

= smk_start_talk
* ["How good?"]
    "How good?" #speaker:player #tone:interested
    "Two denarii a night. That's a week of hauling stone, for one night of hauling sacks." #speaker:hilkiah #tone:pleased
    -> smk_start_talk
* ["Carry sacks from where? You just said that was the last."]
    "Carry sacks from where? You just said that was the last." #speaker:player #tone:dry
    "The last for sale. Today. A man has to eat too." #speaker:hilkiah #tone:smooth, not missing a beat
    -> smk_start_talk
* ["Why at night?"]
    "Why at night?" #speaker:player #tone:curious
    "People are funny in a dry year. They see a sack, they get ideas." #speaker:hilkiah #tone:light
    -> smk_start_talk
+ ["I'll be there."]
    "I'll be there." #speaker:player #tone:flat
    "After dark. The storehouse behind my house." #speaker:hilkiah #tone:pleased
    -> DONE
+ ["Not my kind of work."]
    "Not my kind of work." #speaker:player #tone:cool
    "Then your kind of work is going hungry. Suit yourself." #speaker:hilkiah #tone:shrugging
    -> DONE

=== smk_carry ===
// Night. A cart from Magdala, and the player carries sacks into Hilkiah's storehouse. It's already packed to the roof beams.
"Stack them high. Right to the beams. Careful, the floor isn't level." #speaker:hilkiah #tone:brisk, cheerful
"Thirty more and that's the cart." #speaker:hanun #tone:tired
~ add_clue("smk_full", "Carried sacks into Hilkiah's storehouse at night. It's full to the roof beams.")
-> DONE

=== smk_pay ===
// Dawn. Hilkiah counts out the coins.
"Two denarii. Come again tomorrow night. I'll want you until after the Feast of Booths." #speaker:hilkiah #tone:satisfied
"By then the price will be right." #speaker:hilkiah #tone:quietly pleased
* ["Your storehouse is full. You told them it was the last."]
    "Your storehouse is full. You told them it was the last." #speaker:player #tone:low, hard
    "And? It's my grain. I paid for it. I'll sell it when I like." #speaker:hilkiah #tone:cool, unbothered
    "Come tomorrow or don't. There are plenty of strong backs in Capernaum." #speaker:hilkiah #tone:dismissive
* ["What's the right price?"]
    "What's the right price?" #speaker:player #tone:flat
    "Whatever a hungry man will pay. That's what right means, in a dry year." #speaker:hilkiah #tone:pleasant, sure of himself
* ["Tomorrow night, then."]
    "Tomorrow night, then." #speaker:player #tone:neutral
* [Take the coins and go.]
- -> DONE

// ---------- EXPOSE HIM ----------
=== smk_expose ===
// The player brings Yoezer and a crowd from the market to the storehouse door. Hilkiah opens it, because he has to.
~ smk_choice = "expose"
"The people curse the man who holds back grain, but a blessing rests on the head of the one who sells it." #speaker:yoezer #tone:quiet, cold
"You know the proverb, Hilkiah. Now so does everyone else." #speaker:yoezer #tone:measured
"You'll sell at the spring price. Today." #speaker:yoezer #tone:firm
"...The spring price." #speaker:hilkiah #tone:strangled, furious
"You carried my sacks, fisherman. You took my money." #speaker:hilkiah #tone:low, bitter, to the player
* ["And now I'm giving it back."]
    "And now I'm giving it back." #speaker:player #tone:steady, holding out the coins
    // Hilkiah stares at the coins. The crowd laughs. He doesn't take them.
* ["You paid me to carry. Not to lie for you."]
    "You paid me to carry. Not to lie for you." #speaker:player #tone:cold
    "Everyone lies in a dry year." #speaker:hilkiah #tone:hissing
    "Not everyone." #speaker:yoezer #tone:mild
* [Say nothing.]
- -> smk_end

// ---------- STEAL FROM HIM ----------
=== smk_steal ===
// Night. The player hauls sacks out of the storehouse and leaves them at hungry doors.
~ smk_choice = "steal"
"Where did this come from?" #speaker:townswoman #whisper #tone:startled, at her door
* ["Don't ask."]
    "Don't ask." #speaker:player #whisper #tone:quick
* ["It fell off a cart."]
    "It fell off a cart." #speaker:player #whisper #tone:straight-faced
    "...A very kind cart." #speaker:townswoman #whisper #tone:trying not to laugh
* [Put a finger to his lips and go.]
- "Adonai bless whoever you are." #speaker:townswoman #whisper #tone:tearful
-> DONE

=== smk_robbed ===
// Next morning in the market.
"Thieves! Somebody's robbed me in the night!" #speaker:hilkiah #tone:shrill, furious
"Robbed? Of what? You said that was the last of it!" #speaker:townsman #tone:mocking
"Ha! Of what, Hilkiah!" #speaker:townswoman #tone:laughing
-> smk_end

// ---------- WORK FOR HIM ----------
=== smk_work ===
// After the Feast of Booths. Hilkiah opens the storehouse at last.
~ smk_choice = "work"
"Hilkiah's selling at last. Four times the spring price." #speaker:townsman #tone:bitter
"May his bread choke him." #speaker:townswoman #tone:low, venomous
"My best man! A bonus. You've earned it." #speaker:hilkiah #tone:generous, pleased, to the player
* [Take it.]
    "That's a man who knows how the world works." #speaker:hilkiah #tone:approving
* ["Keep it."]
    "Keep it." #speaker:player #tone:flat
    "...Pride doesn't fill a bowl, fisherman." #speaker:hilkiah #tone:surprised, offended
* [Take it, and hand it straight to the woman at the front of the line.]
    "Charity! With my money! In front of my stall!" #speaker:hilkiah #tone:sputtering
    "With his money now, Hilkiah." #speaker:townswoman #tone:delighted
- -> smk_end

=== smk_end ===
-> END
