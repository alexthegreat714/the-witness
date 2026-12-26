// SIDE QUEST: FINDERS KEEPERS (stolen nets)
// Starts at the net-maker's yard in Capernaum.
VAR fk_ending = ""
VAR fk_knew_mother = false

=== fk_start ===
// Shallum the net-maker stands over empty drying racks.
"Gone. Six nets, gone in the night. A month's work for me and two boys." #speaker:shallum #tone:angry, close to despair
"Somebody's selling them somewhere. Find them and I'll pay you for every one you bring back." #speaker:shallum #tone:urgent
-> fk_start_talk

= fk_start_talk
* ["When did they go?"]
    "When did they go?" #speaker:player #tone:practical
    "Some time after midnight. They were wet on the racks at dark. At dawn, nothing." #speaker:shallum #tone:bitter
    -> fk_start_talk
* ["Who'd steal six nets? You can't hide a net."]
    "Who'd steal six nets? You can't hide a net." #speaker:player #tone:puzzled
    "You can sell one, though. Anywhere on this lake. Nobody asks." #speaker:shallum #tone:sour
    -> fk_start_talk
* ["How would I know they're yours?"]
    "How would I know they're yours?" #speaker:player #tone:curious
    "My floats. I carve a little fish on every one. Three cuts, like this." #speaker:shallum #tone:proud despite everything, scratching it in the dirt
    ~ add_clue("fk_mark", "The net-maker carves a little fish, three cuts, on every float.")
    -> fk_start_talk
+ ["I'll find them."]
    "I'll find them." #speaker:player #tone:steady
    "Adonai bless you. Start on the roads. Nobody carries six nets by boat without being seen." #speaker:shallum #tone:grateful, tired
    -> DONE
+ ["I can't right now."]
    "I can't right now." #speaker:player #tone:apologetic
    "Then I'll be here, staring at empty racks." #speaker:shallum #tone:glum
    -> DONE

=== fk_trail ===
// The player asks around. A shepherd on the Bethsaida road saw something.
"Two boys, before dawn, with bundles on their backs bigger than they were. Heading for Bethsaida." #speaker:ahiah #tone:helpful, offhand
~ add_clue("fk_shepherd", "A shepherd on the Bethsaida road: two boys before dawn with big bundles, heading for Bethsaida.")
-> fk_trail_talk

= fk_trail_talk
* ["How old were they?"]
    "How old were they?" #speaker:player #tone:curious
    "Young. One of them kept falling over and the other kept picking him up." #speaker:ahiah #tone:mildly amused
    -> fk_trail_talk
* ["Did they see you?"]
    "Did they see you?" #speaker:player #tone:curious
    "They saw my dogs. Ran like hares. Bundles and all." #speaker:ahiah #tone:chuckling
    -> fk_trail_talk
+ ["Thanks."]
    "Thanks." #speaker:player #tone:brief
    "If you catch them, don't be too hard. They looked hungry." #speaker:ahiah #tone:mild
    -> DONE

=== fk_boys ===
// Bethsaida. Behind a fish-drying yard, two thin boys are untangling a Capernaum net.
"Run!" #speaker:hanina #tone:panicked
// The player catches the younger one.
"Let go! Let go! We didn't steal them, we found them!" #speaker:shem #tone:terrified, struggling
"Found them on a drying rack in Capernaum?" #speaker:player #tone:dry, holding on
// The older boy comes back for his brother.
"Leave him alone. It was me. He just carries." #speaker:hanina #tone:defiant, scared
-> fk_boys_talk

= fk_boys_talk
* ["Who buys them?"]
    "Who buys them?" #speaker:player #tone:firm
    "Old Shimshai, by the jetty. A quadrans a net. He says that's fair because we've got no father to complain." #speaker:hanina #tone:bitter, flat
    ~ add_clue("fk_shimshai", "The boys sell the nets to Shimshai by the Bethsaida jetty, a quadrans a net.")
    -> fk_boys_talk
* ["Where's your mother?"]
    "Where's your mother?" #speaker:player #tone:softer
    ~ fk_knew_mother = true
    "Tiberias. With her sister. She said she'd send for us." #speaker:hanina #tone:flat, not looking at him
    "That was at the barley harvest." #speaker:shem #tone:small, honest
    "Shut up." #speaker:hanina #tone:hissing, embarrassed
    -> fk_boys_talk
* ["What are your names?"]
    "What are your names?" #speaker:player #tone:calm
    "Why? So you can tell the soldiers?" #speaker:hanina #tone:suspicious
    "Shem. He's Hanina." #speaker:shem #tone:helpful, ignoring his brother
    -> fk_boys_talk
+ [Let go of the younger boy.]
    // The younger boy scrambles to his brother. Neither runs.
    "...Why'd you let go?" #speaker:hanina #tone:confused, wary
    -> DONE

=== fk_fence ===
// Shimshai's store by the Bethsaida jetty, piled with nets, ropes and sails.
"Nets? I buy nets, I sell nets. Where they come from is between a man and Adonai." #speaker:shimshai #tone:oily, smiling
* ["These are Capernaum nets. I'm taking them back."]
    "These are Capernaum nets. I'm taking them back." #speaker:player #tone:flat, firm
    ~ fk_ending = "took_back"
    "Take them, take them. I paid good money, but take them." #speaker:shimshai #tone:sour, backing down
    -> fk_end_took_back
* ["You've been paying orphans to steal. Everyone on this jetty is going to hear it."]
    "You've been paying orphans to steal. Everyone on this jetty is going to hear it." #speaker:player #tone:loud, for the crowd
    ~ fk_ending = "exposed"
    "Lies! He's lying!" #speaker:shimshai #tone:panicking, shouting
    // Fishermen gather. Several recognize their own nets on the pile.
    "That's my net. That's my mark on the float!" #speaker:nahor #tone:outraged
    -> fk_end_exposed
* ["How much for the six with the little fish on the floats?"]
    "How much for the six with the little fish on the floats?" #speaker:player #tone:flat, businesslike
    "For you? A denarius each. They're very fine nets." #speaker:shimshai #tone:delighted, greedy
    -> fk_haggle
* ["Forget the nets for now. Those boys need real work."]
    "Forget the nets for now. Those boys need real work." #speaker:player #tone:quiet, decided
    ~ fk_ending = "work"
    -> fk_end_work

= fk_haggle
* {purse >= 12} ["You paid a quadrans each. I'll give you an issar."]
    "You paid a quadrans each. I'll give you an issar." #speaker:player #tone:cool
    "...Who told you what I paid?" #speaker:shimshai #tone:smile slipping
    "Two issars. And you leave quietly." #speaker:shimshai #tone:sullen
* {purse >= 96} [Pay him what he asks.]
    "A pleasure. Come again." #speaker:shimshai #tone:beaming
* ["Never mind."]
    "Never mind." #speaker:player #tone:flat
    -> fk_fence
- ~ fk_ending = "bought"
-> fk_end_bought

=== fk_end_took_back ===
// Back in Capernaum.
"All six! You found all six!" #speaker:shallum #tone:overjoyed, counting
// On the Bethsaida road, the two boys watch the player go.
-> DONE

=== fk_end_bought ===
// Back in Capernaum.
"All six! Look at them! Not a tear in one!" #speaker:shallum #tone:overjoyed, counting
* ["I had to buy them back."]
    "I had to buy them back." #speaker:player #tone:tired
    "Then I owe you twice. Here. And thank you." #speaker:shallum #tone:grateful, pressing coins on him
* [Say nothing.]
    "Here. You've earned it." #speaker:shallum #tone:grateful
- // In Bethsaida, Shimshai lays out new nets on his pile.
-> DONE

=== fk_end_exposed ===
// The Bethsaida fishermen drag Shimshai's stock out onto the jetty.
"Six of these are from Capernaum. Take them home." #speaker:nahor #tone:gruff, grateful
// The two boys are nowhere to be seen.
-> DONE

=== fk_end_work ===
// The player brings the two boys to the net-maker's yard.
"These are your thieves?" #speaker:shallum #tone:disbelieving
* ["They know nets. They untangled yours faster than you could. Give them work and nothing goes missing."]
    "They know nets. They untangled yours faster than you could. Give them work and nothing goes missing." #speaker:player #tone:persuasive
* ["They're hungry. That's all they are."]
    "They're hungry. That's all they are." #speaker:player #tone:quiet
* {fk_knew_mother} ["Their mother left them at the barley harvest."]
    "Their mother left them at the barley harvest." #speaker:player #tone:low
    "She didn't leave us. She's sending for us." #speaker:hanina #tone:fierce, eyes wet
- // A long pause.
"...A quadrans a net, they said? I'll pay two. And you eat here." #speaker:shallum #tone:gruff, softening
"Two?" #speaker:shem #tone:amazed, small
-> DONE
