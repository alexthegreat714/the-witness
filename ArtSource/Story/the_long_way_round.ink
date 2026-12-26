// SIDE QUEST: THE LONG WAY ROUND (escorting Elisheba)
// Starts at Elisheba's door in Capernaum. The walk goes along the shore road to Magdala.
VAR lw_checkpoint = ""
VAR lw_asa_freed = false
VAR lw_knew_debt = false

=== lw_start ===
// An old widow with a bundle and a walking stick.
"You're Hanan's boy. Good. I need to go to Magdala, and these old legs won't take me alone. My sister's ill." #speaker:elisheba #tone:brisk, determined
"I can pay you in bread. Good bread." #speaker:elisheba #tone:proud
-> lw_start_talk

= lw_start_talk
* ["What's wrong with your sister?"]
    "What's wrong with your sister?" #speaker:player #tone:polite
    "She's old. That's what's wrong with all of us." #speaker:elisheba #tone:short, looking away
    -> lw_start_talk
* ["Why not ask one of your neighbors?"]
    "Why not ask one of your neighbors?" #speaker:player #tone:curious
    "My neighbors talk. You don't. I've watched you." #speaker:elisheba #tone:dry
    -> lw_start_talk
* ["What kind of bread?"]
    "What kind of bread?" #speaker:player #tone:smiling
    "Barley, with fennel seed. My husband's favorite. Don't make that face, it's good." #speaker:elisheba #tone:indignant, pleased
    -> lw_start_talk
+ ["I'll take you."]
    "I'll take you." #speaker:player #tone:kind
    "Good. Carry this. Don't drop it, there's bread in it." #speaker:elisheba #tone:brisk, handing him the bundle
    -> DONE
+ ["Not today."]
    "Not today." #speaker:player #tone:apologetic
    "I'll be here. I'm not going anywhere. That's the trouble." #speaker:elisheba #tone:wry
    -> DONE

=== lw_road ===
// The shore road, past the warm springs. Elisheba talks as she walks.
"My husband walked this road every week for forty years. Salt fish to Magdala, empty baskets home." #speaker:elisheba #tone:fond, a little out of breath
"He'd have liked you. You don't talk too much." #speaker:elisheba #tone:dry, approving
* ["What was his name?"]
    "What was his name?" #speaker:player #tone:gentle
    "Eliakim. He sang badly and he snored worse. I'd give anything to hear either." #speaker:elisheba #tone:soft
* ["You walk faster than I thought you would."]
    "You walk faster than I thought you would." #speaker:player #tone:teasing
    "And you walk slower than I thought you would. We're both disappointed." #speaker:elisheba #tone:tart, amused
* [Offer her your arm.]
    // She looks at the arm. Then she takes it.
    "Only because the road's uneven." #speaker:elisheba #tone:gruff
* [Walk beside her in silence.]
- -> DONE

=== lw_truth ===
// Halfway. She stops to rest on a stone and doesn't get up.
"I lied to you. My sister's been dead six years." #speaker:elisheba #tone:quiet, tired
"My grandson, Asa. Fourteen. He ran off to the salt works at Magdala. He thinks he'll earn enough to keep me." #speaker:elisheba #tone:shaking, holding it together
"I want him home. Before those men use him up." #speaker:elisheba #tone:fierce, pleading
* ["Then we'll go get him."]
    "Then we'll go get him." #speaker:player #tone:steady, kind
    "...Good. Help me up." #speaker:elisheba #tone:relieved, gruff
* ["Why didn't you just tell me?"]
    "Why didn't you just tell me?" #speaker:player #tone:gentle
    "Because nobody walks a day for an old woman's foolish boy. For a dying sister, they do." #speaker:elisheba #tone:wry, sad
* ["Does Asa want to come home?"]
    "Does Asa want to come home?" #speaker:player #tone:careful
    "He'll say no. He's proud. Like his grandfather. Proud and stupid and good." #speaker:elisheba #tone:fond, worried
* [Sit down on the stone beside her.]
    // They sit until she's ready.
    "...All right. All right. Help me up." #speaker:elisheba #tone:steadier
- -> DONE

=== lw_checkpoint_scene ===
// A checkpoint on the road. Two of Antipas's soldiers and a toll man block the way.
"Toll. One denarius each." #speaker:eshban #tone:bored
"A denarius? For walking?" #speaker:elisheba #tone:indignant
"For walking on the tetrarch's road. Or turn around." #speaker:eshban #tone:flat
* {purse >= 32} ["Here. For both of us."]
    "Here. For both of us." #speaker:player #tone:resigned
    ~ lw_checkpoint = "paid"
    "Wise boy." #speaker:eshban #tone:smirking, pocketing it
* ["She's a widow going to her grandson. There's no toll on a widow."]
    "She's a widow going to her grandson. There's no toll on a widow." #speaker:player #tone:firm, polite
    ~ lw_checkpoint = "talked"
    // The soldiers look at the old woman. One of them laughs and waves them through.
    "Go on, grandmother. Before he gives a speech." #speaker:soldier #tone:amused
* [Take her the long way, through the fields above the road.]
    ~ lw_checkpoint = "around"
    "Through the barley? At my age?" #speaker:elisheba #tone:grumbling
    "I'll go slow." #speaker:player #tone:patient
- -> DONE

=== lw_salt_works ===
// The salt works at Magdala. Boys haul baskets of fish and salt between the vats. A foreman watches with a stick.
"Asa! Asa!" #speaker:elisheba #tone:calling, desperate
// A thin boy looks up from the vats, startled.
"Grandmother? What are you doing here?" #speaker:asa #tone:shocked, embarrassed
// The foreman steps in front of him.
"He's bound to me till the new year. He took his wages in advance. Bread, a roof, a blanket." #speaker:zabud #tone:bored, final
"He's a child!" #speaker:elisheba #tone:furious
"He signed. Or he made his mark. Same thing." #speaker:zabud #tone:indifferent
"Grandmother, it's all right. I'm all right. I'll bring you money at the new year." #speaker:asa #tone:trying to sound brave
-> lw_salt_talk

= lw_salt_talk
* ["How much does he owe you?"]
    "How much does he owe you?" #speaker:player #tone:flat
    ~ lw_knew_debt = true
    "Eight denarii. With what he's eaten." #speaker:zabud #tone:bored
    "He eats like a bird. Look at him!" #speaker:elisheba #tone:outraged
    -> lw_salt_talk
* ["Asa. Do you want to stay?"]
    "Asa. Do you want to stay?" #speaker:player #tone:quiet
    "I... It's good work. It's..." #speaker:asa #tone:faltering
    // He looks at his grandmother. His eyes fill.
    "No." #speaker:asa #tone:very small
    -> lw_salt_talk
* [Look at the other boys working the vats.]
    // Cracked hands. Salt sores. None of them older than Asa.
    -> lw_salt_talk
+ {lw_knew_debt} {purse >= 128} [Count out eight denarii for the foreman.]
    ~ lw_asa_freed = true
    "...Fair enough. Get your blanket, boy. It's mine." #speaker:zabud #tone:shrugging, pocketing it
    -> lw_end_freed
+ ["Let's go, Elisheba."]
    "Let's go, Elisheba." #speaker:player #tone:heavy
    -> lw_end

=== lw_end ===
// Outside the salt works. Elisheba stands looking back at the vats.
"The new year. He'll be a skeleton by the new year." #speaker:elisheba #tone:hollow
"Walk me home, boy. I've seen where he is. Now at least I know." #speaker:elisheba #tone:quiet, worn out
-> DONE

=== lw_end_freed ===
// The shore road home. Asa walks between them, carrying the bundle.
"Eight denarii. I'll pay you back. Every quadrans." #speaker:asa #tone:earnest, ashamed
"You'll pay him back in bread. For the rest of his life." #speaker:elisheba #tone:fierce, holding Asa's arm tight
* ["Barley, with fennel?"]
    "Barley, with fennel?" #speaker:player #tone:smiling
    "Every week. Whether you like it or not." #speaker:elisheba #tone:tart, eyes wet
* ["Just take care of her, Asa."]
    "Just take care of her, Asa." #speaker:player #tone:warm
    "I will. I swear it." #speaker:asa #tone:solemn
* [Say nothing. Walk on ahead and let them talk.]
- -> DONE
