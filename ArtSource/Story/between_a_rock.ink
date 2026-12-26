// ANYTIME SIDE QUEST: BETWEEN A ROCK AND A HARD PLACE (unique gear)
// Starts at the top of the Arbel cliffs, where a goatherd is shouting over the edge.

=== br_start ===
// Baruch the goatherd lies on his stomach at the cliff edge, yelling down.
"Hold on! Hold on, Eli! Don't look down!" #speaker:baruch #tone:panicked, shouting
"My boy. He went after a kid that strayed. He's on a ledge and he can't get up, and I can't get down. My knee." #speaker:baruch #tone:desperate, to the player
"Please. I've got rope. It's not long enough, but it's something." #speaker:baruch #tone:pleading
* ["Tie it off on that rock. I'll go down."]
    "Tie it off on that rock. I'll go down." #speaker:player #tone:steady
    "Adonai bless you. Adonai bless you." #speaker:baruch #tone:fumbling with the knot
* ["How far down is he?"]
    "How far down is he?" #speaker:player #tone:looking over the edge
    "Too far. Too far for this rope. Five men tall, maybe more." #speaker:baruch #tone:frantic
* [Take the rope without a word.]
- -> DONE

=== br_climb ===
// The player climbs down the cliff face.
"Abba? Abba, is someone coming?" #speaker:eli #tone:small, crying, from below
"I'm coming, Eli. Stay still. Don't move at all." #speaker:player #tone:calm, straining
"Can the goat stay still too? She won't listen." #speaker:eli #tone:worried
-> DONE

=== br_ledge ===
// The ledge. A boy, maybe eight, clutching a bleating goat kid. Behind them, a black opening in the rock.
"I didn't want to leave her. She's only small." #speaker:eli #tone:sniffling, stubborn
* ["You did right. Now hold on to my neck."]
    "You did right. Now hold on to my neck." #speaker:player #tone:gentle
* ["What's her name?"]
    "What's her name?" #speaker:player #tone:soft, to calm him
    "...Little Bread. Because she's brown." #speaker:eli #tone:small, steadier
    "Good name. Hold on to Little Bread, and I'll hold on to you." #speaker:player #tone:warm
* ["You and that goat are both in trouble when we get up."]
    "You and that goat are both in trouble when we get up." #speaker:player #tone:mock stern
    "...I know." #speaker:eli #tone:sniffling, almost a smile
- // The player notices the cave behind the ledge. The rock around its mouth is blackened by old fire.
-> DONE

=== br_cave ===
// Inside: soot-black walls, bones, broken pots, rusted weapons. Old chains hang from an iron ring above the mouth.
// Josephus tells how Herod's soldiers were lowered down these cliffs in cages to burn the bandits out of their caves. Nothing here says so; the player can put it together from what he sees, or learn the story in the world.
// Among the rust, one blade still bright under the soot.
"What's in there? Is it bones? Is it a dragon?" #speaker:eli #tone:excited, scared, from the ledge
* ["Just old pots. Stay there."]
    "Just old pots. Stay there." #speaker:player #tone:calling back, covering
* ["Bones. Old ones. Stay there."]
    "Bones. Old ones. Stay there." #speaker:player #tone:quiet, honest
    "...I'll stay here." #speaker:eli #tone:very small
* [Say nothing. Pick up the blade.]
- -> DONE

=== br_up ===
// Back at the top. Baruch grabs his son and holds on.
"Eli! Eli, you stupid, brave boy!" #speaker:baruch #tone:weeping, laughing
"I kept her safe, Abba. Look." #speaker:eli #tone:proud, holding up the kid
"Adonai bless you, fisherman. Adonai bless you all your days." #speaker:baruch #tone:fervent, grateful
* ["Keep him away from the edge."]
    "Keep him away from the edge." #speaker:player #tone:tired, smiling
    "I'll tie him to a tree. I'll tie them both to a tree." #speaker:baruch #tone:laughing, wiping his eyes
* ["He's a brave boy. And a stupid goat."]
    "He's a brave boy. And a stupid goat." #speaker:player #tone:amused
    "Her name's Little Bread!" #speaker:eli #tone:indignant
* [Nod, and sit down on the rock to breathe.]
- -> DONE
