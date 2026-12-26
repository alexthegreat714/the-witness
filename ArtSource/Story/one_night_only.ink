// ACT 2 MAIN MISSION (climax): ONE NIGHT ONLY
// The same night: Eleazar's crew raids Avtalion's storehouse to burn the debt records, the player makes his move for the boat, and he faces the informer.
// There is no menu. The road comes from where the player goes when the fire starts:
//   with Eleazar into the storehouse (on_raid), to Yair's back door (on_yair, only if he has walked the law road),
//   or over Avtalion's courtyard wall to Tamar (on_tamar, only if he has walked the outcasts' road).
// This is his point of no return. Whichever road he takes, the other two close for good. The game gives no warning.
// Uses player_name, natan_hurt, trust_eleazar, nh_family_hidden.
VAR a2_road = ""
VAR on_records_burned = false
VAR on_true_accounts = false
VAR on_tamar_out = false
VAR on_boat_taken = false
VAR on_informer_choice = ""
// The game says which of the three is shouted.
VAR on_line = 0

=== on_evening ===
// Evening on the shore. Eleazar crouches beside the player, keeping his voice low.
"Tonight. The storehouse. Menahem's men and mine. Every debt Avtalion holds goes up in smoke." #speaker:eleazar #tone:low, fierce
"Tamar's debt with them. And Abba's. And half the town's." #speaker:eleazar #tone:urgent
-> on_evening_talk

= on_evening_talk
* ["What about the guards?"]
    "What about the guards?" #speaker:player #tone:practical
    "Four at the storehouse. Two drink. The fire will pull the rest out of Avtalion's house." #speaker:eleazar #tone:confident
    -> on_evening_talk
* ["If you burn it, they'll hunt you for the rest of your life."]
    "If you burn it, they'll hunt you for the rest of your life." #speaker:player #tone:quiet
    "They're hunting me now. At least this way I'll have earned it." #speaker:eleazar #tone:wry, tired
    -> on_evening_talk
* ["What about the informer?"]
    "What about the informer?" #speaker:player #tone:low
    "You know who it is. I can see it on you." #speaker:eleazar #tone:watching him
    "Bring them to me after, and it's finished." #speaker:eleazar #tone:hard
    -> on_evening_talk
* ["The boat will be at the harbor. Unguarded, with the whole town at the fire."]
    "The boat will be at the harbor. Unguarded, with the whole town at the fire." #speaker:player #tone:thinking
    "Then take her. She was ours before she was anyone's." #speaker:eleazar #tone:grinning
    -> on_evening_talk
+ ["When?"]
    "When?" #speaker:player #tone:steady
    "Second watch. When you see the smoke, you'll know." #speaker:eleazar #tone:low
    -> DONE

// ---------- THE OUTLAW ROAD ----------
=== on_raid ===
~ a2_road = "outlaw"
// The storehouse, second watch. Eleazar's crew comes over the wall. The player is with them.
"Now! Doors!" #speaker:eleazar #tone:hissing
-> DONE
=== on_shout ===
{ on_line:
- 0: "Guards! Guards at the storehouse!" #speaker:gedaliah #tone:screaming
- 1: "Get the records room! Get the chests!" #speaker:eleazar #tone:shouting
- 2: "Hold the gate! Hold it!" #speaker:menahem #tone:cold, shouting
}
-> DONE

=== on_raid_records ===
// The records room. Shelves of scrolls, chests of tablets. Eleazar holds out a torch to the player.
"You. You put it to them. You've earned it." #speaker:eleazar #tone:breathless, fierce
* [Take the torch and set the shelves alight.]
    ~ on_records_burned = true
    // On camera. The player puts the fire to the records himself.
    "Burn! Burn, all of it!" #speaker:eleazar #tone:laughing, wild
* [Hesitate.]
    "{player_name}! Now, before they come!" #speaker:eleazar #tone:urgent
    // The player has to do it, or Eleazar takes the torch back and does it himself.
- ~ add_clue("on_burned", "The night of the raid: the debt records in Avtalion's storehouse burned.")
-> DONE

// ---------- THE LAW ROAD ----------
=== on_yair ===
~ a2_road = "law"
// The back of the storehouse. Smoke already pouring from the front. Yair opens the little door with his key, white-faced.
"They're burning the scrolls. The false ones. Let them." #speaker:yair #whisper #tone:shaking, decided
"But the true count is in my father's private room. If it burns too, nobody can ever prove anything." #speaker:yair #whisper #tone:urgent
-> on_yair_talk

= on_yair_talk
* ["Your father will know it was you."]
    "Your father will know it was you." #speaker:player #whisper #tone:quiet
    "He'll know. Let him. I'm tired of eating alone." #speaker:yair #whisper #tone:trembling, steady
    -> on_yair_talk
* ["Are you sure?"]
    "Are you sure?" #speaker:player #whisper #tone:gentle
    "No. Hurry, before I stop being brave." #speaker:yair #whisper #tone:half laughing, scared
    -> on_yair_talk
+ [Go in.]
    // The player and Yair carry the true accounts out the back through the smoke, past men running toward the fire.
    ~ on_true_accounts = true
    ~ add_clue("on_accounts", "The night of the raid: Yair and I carried his father's true accounts out of the storehouse.")
    -> DONE

=== on_yoezer_dawn ===
// Dawn. Yoezer's courtyard. Yoezer in his night robe, with ash on the step from the fire across town.
"Hanan's son. And Avtalion's son. Together, at dawn, smelling of smoke." #speaker:yoezer #tone:quiet, grave
"The true accounts. In my father's hand. Every debt in Capernaum, as it really is." #speaker:yair #tone:exhausted, steady
// Yoezer turns the first sheet over in his ink-stained fingers for a long time.
"...Then the elders will hear it. In the open, before everyone. Adonai help us all." #speaker:yoezer #tone:heavy, decided
-> DONE

// ---------- THE OUTCASTS' ROAD ----------
=== on_tamar ===
~ a2_road = "outcasts"
// Avtalion's courtyard. Every man in the house is running toward the fire. The player comes over the wall.
// Shelamzion is standing in the kitchen yard with a lamp, as if she were waiting.
"...You took your time." #speaker:shelamzion #tone:low, flat
-> on_tamar_talk

= on_tamar_talk
* ["Get out of my way."]
    "Get out of my way." #speaker:player #tone:hard
    "I'm not in your way. I'm holding the lamp." #speaker:shelamzion #tone:dry
    -> on_tamar_talk
* ["Come with us."]
    "Come with us." #speaker:player #tone:quiet
    "I'm too old to run, and this is the only house I know. Take her. Go." #speaker:shelamzion #tone:tired, firm
    -> on_tamar_talk
+ [Find Tamar.]
    // Tamar is already awake, shawl around her shoulders, eyes huge.
    "{player_name}? Is it a fire? Is the house on fire?" #speaker:tamar #tone:frightened, half asleep
    -> on_tamar_go

= on_tamar_go
* ["We're going home, Tamar. Right now."]
    "We're going home, Tamar. Right now." #speaker:player #tone:gentle, urgent
    "Home? Really home?" #speaker:tamar #tone:disbelieving
* ["It's a game. Like the crying game. Be very quiet and hold my hand."]
    "It's a game. Like the crying game. Be very quiet and hold my hand." #speaker:player #whisper #tone:whispering, playful, strained
    "I always win the quiet game too." #speaker:tamar #whisper #tone:whisper, solemn
* [Pick her up without a word.]
    // She wraps her arms around his neck and doesn't let go.
- ~ on_tamar_out = true
// Shelamzion opens the back gate, and turns her back so she won't see which way they go.
"Go with Adonai, child." #speaker:shelamzion #tone:very quiet
-> DONE

=== on_yose_hides ===
// The Bethsaida road, before dawn. Yose waits at the rocks with a lamp turned low.
{ nh_family_hidden:
    "Hodiah's in the shepherd's hut with her three. One more small one won't crowd it." #speaker:yose #tone:gentle
- else:
    "The shepherd's hut past the rocks. Clean, and nobody comes near it." #speaker:yose #tone:gentle
}
"Hello, Tamar. I'm Yose. I'm your brother's friend. I won't come close." #speaker:yose #tone:soft, from a distance
"...Hello." #speaker:tamar #tone:shy, clinging to the player
-> DONE

// ---------- THE BOAT (any road) ----------
=== on_boat ===
// The harbor, emptied by the fire. The family's boat sits at her mooring. One of Avtalion's crew sleeps in her bottom.
* [Cut the mooring and push off quietly.]
    // The crewman wakes halfway out and goes over the side, yelling.
* [Wake him.]
    "Get out of my father's boat." #speaker:player #tone:low, cold
    "Your father's? ...All right. All right! I never liked her anyway, she leaks." #speaker:pashhur #tone:startled, scrambling out
* [Throw him over the side.]
    // A splash, and spluttering curses from the water.
- ~ on_boat_taken = true
"She leaks. She always did. Hello, girl." #speaker:player #whisper #tone:quiet, almost laughing
-> DONE

// ---------- THE INFORMER (any road) ----------
=== on_informer ===
{ natan_hurt:
    // Shiphrah's house. She sits by Natan's bed in the dark. She knows why the player has come.
    "So. You know." #speaker:shiphrah #tone:flat, not turning around
    "You did this to him. You and your extra denarius. And they paid me. Why shouldn't somebody pay?" #speaker:shiphrah #tone:shaking, bitter
- else:
    // Judah's tannery, among the drying hides. He's packing a bag.
    "So. You know." #speaker:judah #tone:flat, not stopping
    "Everybody sells something, boy. Hides, fish, men. I just sell what pays best." #speaker:judah #tone:cold, tired
}
-> on_informer_talk

= on_informer_talk
* ["Abiud has three children."]
    "Abiud has three children." #speaker:player #tone:quiet
    { natan_hurt:
        "And I have one. Who can't walk. Because of you." #speaker:shiphrah #tone:breaking
    - else:
        "Then he should have stayed away from the Jordan." #speaker:judah #tone:flat
    }
    -> on_informer_talk
* ["You gave them my name."]
    "You gave them my name." #speaker:player #tone:hard
    { natan_hurt:
        "Twice. I'd do it again." #speaker:shiphrah #tone:shaking, defiant
    - else:
        "No. Never yours. Your brother was worth more to me free." #speaker:judah #tone:matter-of-fact
    }
    -> on_informer_talk
+ [Decide.]
    -> on_informer_choose

= on_informer_choose
* ["Go. Leave Capernaum, and never come back."]
    "Go. Leave Capernaum, and never come back." #speaker:player #tone:low
    ~ on_informer_choice = "exiled"
    { natan_hurt:
        "And leave my son? To who? To you?" #speaker:shiphrah #tone:sobbing
    - else:
        "...Gladly." #speaker:judah #tone:curt, shouldering the bag
    }
* ["I forgive you. I don't know how, but I do."]
    "I forgive you. I don't know how, but I do." #speaker:player #tone:quiet, shaking
    ~ on_informer_choice = "forgiven"
    { natan_hurt:
        // Shiphrah stares at him. Then she puts her face in her hands.
        "...Why? Why would you?" #speaker:shiphrah #whisper #tone:broken, whispering
    - else:
        "...Fool." #speaker:judah #tone:quiet, not sure
    }
* ["You'll tell the elders. All of it. Tomorrow."]
    "You'll tell the elders. All of it. Tomorrow." #speaker:player #tone:hard
    ~ on_informer_choice = "elders"
    { natan_hurt:
        "...Yes. Yes. Adonai help me, I'm so tired of it." #speaker:shiphrah #tone:broken
    - else:
        "The elders. Ha. If I live till morning." #speaker:judah #tone:bitter
    }
* [Take them to Eleazar.]
    ~ on_informer_choice = "eleazar"
    { natan_hurt:
        "Eleazar? No. No. Please. Not for Natan's sake. For Natan's sake!" #speaker:shiphrah #tone:terrified, pleading
    - else:
        "...So that's how it ends. All right." #speaker:judah #tone:pale, steady
    }
* {not natan_hurt} [Kill him.]
    ~ on_informer_choice = "killed"
    // On camera, in the player's control. No cutscene. Afterward, the room is very quiet.
- -> END
