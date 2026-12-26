// ACT 2 ROAD JOB (outcasts' road): NOBODY HOME
// Starts on the Bethsaida road, where Yose waits for the player at the lepers' rocks.
// Uses player_name and touched_yose.
VAR nh_family_hidden = false
// The game says which of the three is said.
VAR nh_line = 0
=== nh_yose ===
"They're taking families now. Wives, children, to make the men talk, or to make the ones still free come in." #speaker:yose #tone:low, urgent
"Abiud's wife and his three. Tonight, or tomorrow at dawn. We can hide them. Nobody looks for anyone with us." #speaker:yose #tone:steady
-> nh_yose_talk
= nh_yose_talk
* ["How do you know?"]
"How do you know?" #speaker:player #tone:careful
"Soldiers talk on the road. They think lepers are deaf as well as dead." #speaker:yose #tone:dry
    -> nh_yose_talk
* ["She thinks I gave her husband's name."]
"She thinks I gave her husband's name." #speaker:player #tone:heavy
"Then she'll have to decide what she thinks more: that you did, or that she wants her children free." #speaker:yose #tone:plain
    -> nh_yose_talk
* ["Won't they get sick, staying with you?"]
"Won't they get sick, staying with you?" #speaker:player #tone:worried
"There's the old shepherd's hut past our rocks. Clean. Empty. Close enough that nobody comes near." #speaker:yose #tone:practical
    -> nh_yose_talk
+ ["I'll bring them."]
"I'll bring them." #speaker:player #tone:decided
"Before the cocks crow. After that, the road has eyes." #speaker:yose #tone:serious
    -> DONE
=== nh_family ===
// Night. Abiud's house. His wife, Hodiah, opens the door a crack and sees who it is.
"You. You have the nerve to come to my door." #speaker:hodiah #tone:shaking, furious, quiet
-> nh_family_talk
= nh_family_talk
* ["They're coming for you and the children. Tonight or at dawn."]
"They're coming for you and the children. Tonight or at dawn." #speaker:player #tone:low, urgent
"...How would you know that, unless you're one of them?" #speaker:hodiah #tone:bitter
    -> nh_family_talk
* ["I didn't give Abiud's name. I swear it before Adonai."]
"I didn't give Abiud's name. I swear it before Adonai." #speaker:player #tone:steady
"Everyone swears. My husband's in Tiberias, and everyone swears." #speaker:hodiah #tone:hollow
    -> nh_family_talk
* [Look past her at the children asleep on the mat.]
// Ittai and Tirzah asleep on the mat. The youngest, baby Yoash, is still in the cradle. Hodiah follows his eyes, and her face changes.
-> nh_family_talk
+ ["Hate me tomorrow. Tonight, come with me."]
"Hate me tomorrow. Tonight, come with me." #speaker:player #tone:quiet
"...Where?" #speaker:hodiah #tone:barely audible
"The Bethsaida road. Where nobody looks." #speaker:player #tone:low
    -> DONE
=== nh_move ===
// The dark road out of town. Hodiah carries the baby; the player carries the middle child asleep; the oldest walks, holding his mother's cloak.
{ nh_line:
- 0: "Are we going to see Abba?" #speaker:ittai #whisper #tone:sleepy, hopeful
- 1: "Shh. Walk where I walk." #speaker:player #whisper #tone:gentle
- 2: "Torch on the road behind us. Off the path, now." #speaker:player #whisper #tone:sharp
}
-> DONE
=== nh_camp ===
// The shepherd's hut past the lepers' rocks. Yose stands at a distance, a bundle of bread on a flat stone.
"Bread. Water in the jar. Nobody comes past our rocks." #speaker:yose #tone:calling from a distance, gentle
"...Thank you." #speaker:hodiah #tone:stiff, then breaking
~ nh_family_hidden = true
* [Set the sleeping child down on the mat.]
* ["Abiud will come home. The elders are working on it."]
"Abiud will come home. The elders are working on it." #speaker:player #tone:soft
"Don't. Don't promise me anything." #speaker:hodiah #tone:tired
* [Go without a word.]
- // As the player turns to go, Hodiah speaks without looking at him.
"If you didn't give his name... I'm sorry for what I said at my door." #speaker:hodiah #tone:quiet, grudging
-> END
