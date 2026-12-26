// ANYTIME SIDE QUEST (around the lake): TAKE THE WATERS (story)
// Starts at Old Malluch's net-mending spot at the Capernaum harbor, which is empty. Uses tt_gave_coin.
VAR tkw_told = ""

=== tkw_start ===
// The harbor. Old Malluch's stool and nets, but no Malluch. A fisherman mending nearby looks up.
"Looking for Malluch? He's gone to the hot springs south of Tiberias. Third time this month." #speaker:amariah #tone:worried
"Some man sells water there that cures everything. Malluch's been buying it. Jars of it. He's spent every quadrans he had." #speaker:amariah #tone:low
{ tt_gave_coin:
    "He even sold that old coin of Herod's he was so proud of." #speaker:amariah #tone:quiet
}
-> DONE

=== tkw_springs ===
// Hammath, the hot springs south of Tiberias. Steam, the sick and the lame lying in the warm pools, and a man with a cart of sealed jars.
"Water from the secret spring! Deep in the rock, where no one else can reach! One jar heals what the pools only soothe!" #speaker:menekrates #tone:loud, practiced
"Two denarii a jar. One jar a week, for a month, and your sickness is gone!" #speaker:menekrates #tone:warm, convincing
-> tkw_springs_talk

= tkw_springs_talk
* ["Where's the secret spring?"]
    "Where's the secret spring?" #speaker:player #tone:curious
    "If I told you, it wouldn't be a secret. And if it weren't secret, everyone would sell it." #speaker:menekrates #tone:smooth
    -> tkw_springs_talk
* ["Has anyone ever been healed?"]
    "Has anyone ever been healed?" #speaker:player #tone:skeptical
    "Hundreds! Thousands! They don't come back, because they're well!" #speaker:menekrates #tone:delighted with himself
    -> tkw_springs_talk
* [Watch where he fills his jars.]
    // At dusk, the seller fills his jars from the public cistern behind the bathhouse and stirs a handful of salt into each.
    ~ add_clue("tkw_cistern", "The water seller fills his jars from the public cistern behind the bathhouse and stirs salt into them.")
    -> tkw_springs_talk
+ [Find Malluch.]
    -> tkw_malluch

=== tkw_malluch ===
// Old Malluch sits by a warm pool with three jars beside him, his feet in the water, smiling.
"Hanan's boy! Come, sit, put your feet in. I feel twenty years younger. Well. Ten." #speaker:malluch #tone:cheerful, frail
"Two more jars and my knees will be new. The man says so." #speaker:malluch #tone:hopeful
-> tkw_malluch_talk

= tkw_malluch_talk
* ["How much have you spent on it?"]
    "How much have you spent on it?" #speaker:player #tone:careful
    "What does an old man need money for? Bread, and a place to sit. I have both." #speaker:malluch #tone:waving it away
    -> tkw_malluch_talk
* ["Do your knees feel better?"]
    "Do your knees feel better?" #speaker:player #tone:gentle
    "...Some days. Some days they do." #speaker:malluch #tone:wanting to believe it
    -> tkw_malluch_talk
+ [Decide what to tell him.]
    -> tkw_choose

= tkw_choose
* ["Malluch. It's cistern water. I watched him fill the jars."]
    "Malluch. It's cistern water. I watched him fill the jars." #speaker:player #tone:quiet, steady
    ~ tkw_told = "truth"
    // A long silence. Malluch looks at the jars, and then at the steam on the water.
    "...Of course it is. Of course. An old fool and his money." #speaker:malluch #tone:small, ashamed
    "Don't tell the others at the harbor. Let me tell it. I'll make it a better story." #speaker:malluch #tone:shaky, trying for a smile
* [Expose the seller in front of everyone at the springs.]
    ~ tkw_told = "public"
    "Ask him where the secret spring is! It's the cistern behind the bathhouse! I watched him fill every jar!" #speaker:player #tone:loud
    // The crowd turns on the seller. He abandons his cart and runs. Malluch watches, and doesn't say anything at all.
* ["Let me take you home, Malluch. The pools at home are just as warm."]
    "Let me take you home, Malluch. The pools at home are just as warm." #speaker:player #tone:gentle
    ~ tkw_told = "kept_quiet"
    "...Are they? Maybe. Maybe I'll come home." #speaker:malluch #tone:tired, uncertain
- -> tkw_home

=== tkw_home ===
// Days later. The Capernaum harbor. Old Malluch at his nets again.
{
- tkw_told == "truth":
    "Did I ever tell you about the time I bought a jar of cistern water for two denarii? Sit, sit. It's a good one." #speaker:malluch #tone:wry, warm
- tkw_told == "public":
    "You shamed him in front of everyone. Good. He deserved it." #speaker:malluch #tone:quiet
    "You shamed me with him. I'll get over it. Give me a year." #speaker:malluch #tone:not looking up, not unkind
- else:
    "My knees are no better. But the walk home did them good. You did them good." #speaker:malluch #tone:soft
}
-> END
