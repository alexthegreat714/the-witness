// ACT 1 MAIN MISSION (outcasts' road): OUT OF SIGHT
// Starts at the family house at dusk, where Ezra is hidden. Only open if ezra_alive.
// Uses player_name, ezra_alive, gave_menahem_tablet, yose_trust and touched_yose.
VAR os_ezra_with_yose = false
// These two belong to Old Friends, and move there when it is built.
VAR yose_trust = 0
VAR touched_yose = false

=== os_house ===
// Dusk. Soldiers are going door to door down the street, banging on gates.
"They're searching every house on the street. Every one." #speaker:hanan #tone:urgent, low, at the gate
"If they find him here, they take all of us." #speaker:hanan #tone:frightened, hard
"I can't walk far. Don't wait for me. Leave me." #speaker:ezra #whisper #tone:weak, proud
-> os_house_talk

= os_house_talk
* ["Abba, where's safe?"]
    "Abba, where's safe?" #speaker:player #tone:urgent
    "Nowhere in this town. Not tonight." #speaker:hanan #tone:hollow
    -> os_house_talk
* ["Where are your friends, Ezra?"]
    "Where are your friends, Ezra?" #speaker:player #tone:quick
    "Arbel. Too far, tonight. Too far for me." #speaker:ezra #whisper #tone:weak
    -> os_house_talk
* ["How long until they reach us?"]
    "How long until they reach us?" #speaker:player #tone:tense
    "Six doors. Five, now." #speaker:hanan #tone:watching the street
    -> os_house_talk
+ ["Nobody's leaving you. I know a place they won't follow."]
    "Nobody's leaving you. I know a place they won't follow." #speaker:player #tone:firm
    -> os_house_lift
+ [Lift him without a word.]
    -> os_house_lift

= os_house_lift
"...You're as stubborn as your brother." #speaker:ezra #whisper #tone:wry, pained
-> DONE

=== os_streets ===
// The player carries Ezra through the dark lanes toward the Bethsaida road. Soldiers' voices carry from the next street.
{shuffle:
- "Open up! In the tetrarch's name!" #speaker:soldier #tone:shouting, banging
- "Check the roofs! They like roofs, these people!" #speaker:soldier #tone:impatient
- "Nothing in this one. Next!" #speaker:soldier #tone:bored
}
-> DONE

=== os_camp ===
// The lepers' rocks on the Bethsaida road. Shapes sit up around a small fire.
"Unclean! Unclean!" #speaker:eliab #tone:hoarse, warning
{
- touched_yose:
    "{player_name}! What are you... who is that?" #speaker:yose #tone:startled, glad
- yose_trust > 0:
    "{player_name}? Who's that you're carrying?" #speaker:yose #tone:startled, wary
- else:
    "Stay back! You don't want to come in here." #speaker:yose #tone:sharp, wary
    "...{player_name}? It's Yose. From the shore. What are you doing?" #speaker:yose #tone:confused
}
"Soldiers are looking for him. They won't come in here." #speaker:player #tone:out of breath, urgent
"No. They won't." #speaker:yose #tone:quiet, understanding
-> os_camp_talk

= os_camp_talk
* ["Can you keep him hidden?"]
    "Can you keep him hidden?" #speaker:player #tone:pleading
    "We're hidden from everyone already. One more makes no difference." #speaker:yose #tone:dry, bitter
    -> os_camp_talk
* ["Are you sure they won't come in?"]
    "Are you sure they won't come in?" #speaker:player #tone:anxious
    "Would you?" #speaker:yose #tone:flat
    -> os_camp_talk
+ [Bring him to the fire.]
    "Bring him by the fire. Quick, before they see the torches." #speaker:yose #tone:decisive
    -> DONE

=== os_soldiers ===
// Torches stop at the edge of the rocks. Two soldiers look in.
"Someone went this way. I heard him." #speaker:soldier #tone:suspicious
"It's the lepers. If he went in there, he's as good as dead. Leave him." #speaker:soldier #tone:disgusted, turning away
"Unclean! Unclean!" #speaker:eliab #tone:loud, mocking
// The torches go back down the road.
"Ha! That's the only thing that word was ever good for!" #speaker:yose #tone:laughing, bitter
-> DONE

=== os_leaving ===
// Before the player goes home that night.
"Wash your clothes and stay out of the house until evening tomorrow. Your mother will thank you." #speaker:yose #tone:dry, kind
"We'll keep him. Nobody looks at us, so nobody will look at him." #speaker:yose #tone:steady
~ os_ezra_with_yose = true
* ["Thank you, Yose."]
    "Thank you, Yose." #speaker:player #tone:quiet, sincere
    "Don't thank me. Bring bread next time." #speaker:yose #tone:gruff, pleased
* ["What do you need? Out here?"]
    "What do you need? Out here?" #speaker:player #tone:concerned
    "Oil for the lamps. Nobody will sell to us." #speaker:yose #tone:plain
* [Clasp his shoulder and go.]
    // Yose goes very still under his hand.
- -> DONE

=== os_ezra ===
// Days later. Ezra sits up by the fire, thinner, his color back.
"Fisherman. Sit." #speaker:ezra #tone:stronger, warm
{
- gave_menahem_tablet:
    "Menahem has the tablet now. Do you even know what you gave him?" #speaker:ezra #tone:curious, not angry
- nq_choice == "sold" || nq_choice == "run":
    // Not in the storyboard: he has sold it by now.
    "You sold the tablet? Do you even know what you were carrying?" #speaker:ezra #tone:low, serious
- else:
    "You still have the tablet? Do you know what you're carrying?" #speaker:ezra #tone:low, serious
}
* ["Numbers. Avtalion's numbers."]
    "Numbers. Avtalion's numbers." #speaker:player #tone:unsure
* [Say nothing.]
- "The tolls at the booth, Avtalion buys those. He pays Antipas up front, and what he takes over the price is his. That's the law." #speaker:ezra #tone:explaining, patient
"But the harvest tax isn't his. He only carries it to Tiberias for the tetrarch." #speaker:ezra #tone:low
"That tablet is what he took from the harvest. And beside it, what reached Tiberias." #speaker:ezra #tone:quiet, grim
~ add_clue("os_harvest", "Ezra: the booth's tolls are Avtalion's to keep once he pays Antipas. The harvest tax is not his; he only carries it to Tiberias. The tablet lists what he took from the harvest beside what reached Tiberias.")
"Antipas crucifies men for less. Whoever holds that tablet holds Avtalion's life in his hand." #speaker:ezra #tone:hard, certain
-> os_ezra_talk

= os_ezra_talk
* ["Is that why you stole it?"]
    "Is that why you stole it?" #speaker:player #tone:direct
    "I stole it because I could. I only understood it after." #speaker:ezra #tone:wry, honest
    -> os_ezra_talk
* ["You nearly died for it."]
    "You nearly died for it." #speaker:player #tone:quiet
    "Men have died for a lot less." #speaker:ezra #tone:dry
    -> os_ezra_talk
* ["Who else knows what it means?"]
    "Who else knows what it means?" #speaker:player #tone:careful
    "Menahem. Avtalion, of course. And whoever Avtalion answers to." #speaker:ezra #tone:thoughtful
    -> os_ezra_talk
* ["What will you do now?"]
    "What will you do now?" #speaker:player #tone:curious
    "Heal. Then go home to Gamla, if they'll have back a man who got caught in a fishing net." #speaker:ezra #tone:wry
    -> os_ezra_talk
+ [Stand to go.]
    "Thank you, fisherman. For the nets, and for the road." #speaker:ezra #tone:sincere, quiet
    -> END
