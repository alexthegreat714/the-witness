// ANYTIME SIDE QUEST: WHAT REMAINS (the gleaners)
// Starts at the edge of a reaped field outside town, where the foreman is driving the widows off.
VAR wr_choice = ""

=== wr_start ===
// Morning. Widows with baskets at the edge of a reaped field. The corners have been reaped bare. A foreman, Gershom, waves them off.
"Off! The master's corners are reaped this year. Go beg in town." #speaker:gershom #tone:impatient, loud
"The corners belong to the poor! It's written in the Law!" #speaker:elisheba #tone:indignant, shaking her basket
"Then let the writing feed you." #speaker:gershom #tone:sneering
// Elisheba sees the player.
"Hanan's boy. You saw that." #speaker:elisheba #tone:bitter, tired
-> wr_start_talk

= wr_start_talk
* ["Whose field is it?"]
    "Whose field is it?" #speaker:player #tone:quiet
    "Phineas's. He lives in Tiberias now and eats at the tetrarch's table. He hasn't seen this field in two summers." #speaker:elisheba #tone:dry
    ~ add_clue("wr_phineas", "The field belongs to Phineas, who lives in Tiberias. His foreman Gershom runs it.")
    -> wr_start_talk
* ["Has he always done this?"]
    "Has he always done this?" #speaker:player #tone:curious
    "Not while the old foreman lived. Old Gaius left the corners wide enough to lie down in." #speaker:elisheba #tone:fond, then hard
    -> wr_start_talk
* ["How much do you need to get through the winter?"]
    "How much do you need to get through the winter?" #speaker:player #tone:gentle
    "More than I'll get. Less than I'm owed. Same as every year." #speaker:elisheba #tone:matter-of-fact
    -> wr_start_talk
+ ["I'll talk to him."]
    "I'll talk to him." #speaker:player #tone:firm
    -> wr_shame
+ [Walk over and put a coin in the foreman's hand.]
    -> wr_pay
+ ["Come back tonight. I'll keep watch."]
    "Come back tonight. I'll keep watch." #speaker:player #tone:low
    "Glean in the dark? Like thieves?" #speaker:elisheba #tone:offended, then thinking
    "...Well. The Law doesn't say what hour." #speaker:elisheba #tone:dry
    -> wr_night

// ---------- SHAME HIM ----------
=== wr_shame ===
~ wr_choice = "shame"
// The player walks into the field, in front of the reapers.
"When you reap your field, don't reap it to the very edges. Leave them for the poor and the stranger. That's the Law." #speaker:player #tone:loud, steady
"Is your master above it? Or are you?" #speaker:player #tone:hard
// The reapers have stopped work. They're listening.
"He's right. My father always left the corners." #speaker:ahiam #tone:quiet, stubborn
"...Glean, then! Glean, and be quick about it!" #speaker:gershom #tone:furious, backing down
-> wr_end

// ---------- PAY HIM OFF ----------
=== wr_pay ===
~ wr_choice = "pay"
"For a denarius, I'm blind until the Sabbath." #speaker:gershom #tone:amused, pocketing it
"Go on, then, old women. Quick, before I can see again." #speaker:gershom #tone:mocking
-> DONE

=== wr_pay_again ===
// After the Sabbath. Elisheba finds the player in town.
"He's back. He wants another denarius, or we're off the field." #speaker:elisheba #tone:weary, angry
"I told you. You can't pay a man like that once." #speaker:elisheba #tone:flat
* ["Then I'll pay him again."]
    "Then I'll pay him again." #speaker:player #tone:tired
    "And again, and again, until you're gleaning beside us." #speaker:elisheba #tone:sharp, not unkind
* ["You're right. I'll find another way."]
    "You're right. I'll find another way." #speaker:player #tone:low
    "Good. I'd rather owe you an idea than a denarius." #speaker:elisheba #tone:dry
* [Say nothing.]
- -> wr_end

// ---------- GLEAN AT NIGHT ----------
=== wr_night ===
~ wr_choice = "night"
// Moonlight. The widows glean in silence while the player watches the road.
"Quicker, Rachel. Leave the poor stalks, take the full ones." #speaker:elisheba #whisper #tone:businesslike
"Like Ruth in the old days. Only nobody's Boaz." #speaker:jerusha #whisper #tone:dry, amused
* ["I'm standing right here."]
    "I'm standing right here." #speaker:player #whisper #tone:mock offended
    "You're a boy and you smell of fish. Watch the road." #speaker:elisheba #whisper #tone:tart
* [Keep your eyes on the road.]
- -> DONE

=== wr_dawn ===
// Dawn. Gershom arrives early and sees the full baskets.
"Thieves! Stealing my master's grain!" #speaker:gershom #tone:shouting
"We took the corners and nothing else. What the Law gives us." #speaker:elisheba #tone:calm, proud
* ["I watched them all night. Corners, and nothing more."]
    "I watched them all night. Corners, and nothing more." #speaker:player #tone:steady
    "A fisherman's word. Worth a fish." #speaker:gershom #tone:sneering
* [Step between Gershom and the widows.]
    // Gershom looks at the player, and doesn't come any closer.
- "Tell it to the master." #speaker:gershom #tone:sneering
"I will. I'll tell him in front of the whole synagogue." #speaker:elisheba #tone:sharp
-> wr_end

=== wr_end ===
// Later, at her door. Elisheba presses a warm loaf into the player's hands.
"From the corners. I told you it was good bread." #speaker:elisheba #tone:warm, gruff
-> END
