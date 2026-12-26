// ANYTIME SIDE QUEST (around the lake): LOW-HANGING FRUIT (better prices)
// Starts at a fig orchard in Gennesaret, where the owner's family is losing fruit every night.
VAR lh_way = ""

=== lh_start ===
// Old Hosea, the orchard owner, and his daughter-in-law Basemath among half-stripped trees.
"Every night. Every night they come, and every morning there's less." #speaker:hosea #tone:tired, angry
"With grain this dear, a fig is worth stealing. I don't blame them. I just can't feed them." #speaker:basemath #tone:practical, worn
-> lh_start_talk

= lh_start_talk
* ["How many come?"]
    "How many come?" #speaker:player #tone:practical
    "I've never seen them. Small feet. Many of them. They're gone before the dog wakes." #speaker:hosea #tone:grumbling
    ~ add_clue("lh_feet", "Hosea's orchard: the thieves have small feet, and there are many of them.")
    -> lh_start_talk
* ["What will you do if I catch them?"]
    "What will you do if I catch them?" #speaker:player #tone:careful
    "That depends who they are." #speaker:basemath #tone:even
    -> lh_start_talk
+ ["I'll watch tonight."]
    "I'll watch tonight." #speaker:player #tone:easy
    "Up in the big tree. You can see the whole orchard from there. Don't fall asleep." #speaker:hosea #tone:gruff
    -> DONE

=== lh_watch ===
// Night, up in the biggest fig tree. Shapes slip over the wall. Children, five of them, with sacks. One of them the player knows: a boy from Capernaum who mends nets at the harbor.
"Quick. Only the ripe ones. Don't break the branches, or he'll know." #speaker:keturah #whisper #tone:businesslike
"I'm hungry. Can I eat one now?" #speaker:tola #whisper #tone:small
"Eat one, then. Just one." #speaker:keturah #whisper #tone:soft
* [Drop out of the tree in front of them.]
    "Running won't help. I know half of you." #speaker:player #tone:calm
    // They freeze. The smallest starts to cry.
* ["Keep picking. Leave the green ones."]
    "Keep picking. Leave the green ones." #speaker:player #whisper #tone:dry, from the branches
    // Five faces turn up toward the tree, white in the moonlight.
* [Wait, and follow them home.]
    // They go back over the wall with full sacks. The player follows them all the way to Capernaum.
- -> lh_children

=== lh_children ===
// The children, caught. The oldest girl, Keturah, stands in front of the others.
"It was me. They just carry. Take me to the old man if you want." #speaker:keturah #tone:defiant, shaking
-> lh_children_talk

= lh_children_talk
* ["Where are your parents?"]
    "Where are your parents?" #speaker:player #tone:gentle
    "Working. Somebody's field. Somebody's boat. There's no bread till the day's paid." #speaker:keturah #tone:flat
    -> lh_children_talk
* ["How long have you been coming here?"]
    "How long have you been coming here?" #speaker:player #tone:quiet
    "Since the wheat ran out. A month." #speaker:keturah #tone:honest
    -> lh_children_talk
+ [Decide.]
    -> lh_choose

= lh_choose
* [Bring them to Hosea.]
    ~ lh_way = "brought"
    -> lh_hosea
* ["Go home. And don't come back here."]
    "Go home. And don't come back here." #speaker:player #tone:firm
    ~ lh_way = "sent_off"
    "...You won't tell?" #speaker:keturah #tone:disbelieving
    "Go." #speaker:player #tone:low
    -> lh_end
* [Pay Hosea for the figs yourself.]
    ~ lh_way = "paid"
    -> lh_hosea

=== lh_hosea ===
// Morning. Hosea and Basemath look at the five children lined up in the orchard.
"Children. Of course it's children." #speaker:hosea #tone:tired, not angry
{ lh_way == "paid":
    "Here. For the figs they took. However many it was." #speaker:player #tone:steady, holding out coins
    "...Hm. Keep it. Hire them instead. Picking season's coming, and my back isn't." #speaker:hosea #tone:gruff, softening
- else:
    "What do I do with five thieves? Feed them to the dog?" #speaker:hosea #tone:dry
    "Put them to work. The harvest's soon, and you can't pick it alone." #speaker:basemath #tone:practical
}
"A basket of figs a day, if you pick well. And you pick only what I tell you." #speaker:hosea #tone:stern, a twinkle
"...A whole basket?" #speaker:tola #tone:amazed, small
-> lh_end

=== lh_end ===
// If the player sent the children off, Hosea's orchard still loses fruit now and then, and he never knows why.
{ lh_way != "sent_off":
    "You. Fisherman. Come to me when you want figs. I'll give you the price I give my own family." #speaker:hosea #tone:gruff, grateful
}
-> END
