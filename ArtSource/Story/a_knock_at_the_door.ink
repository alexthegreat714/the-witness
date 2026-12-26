// ACT 2 MAIN MISSION (the turn): A KNOCK AT THE DOOR
// Starts at night, when soldiers come through Capernaum with the agent's list. Zebulun the carter is on it.
// Uses player_name. The game sets sw_warned if the soldier from Second Wind warned the player beforehand.
VAR sw_warned = false
VAR kd_choice = ""
=== kd_warning ===
// Only if sw_warned. Evening. The soldier from the wrestling ring finds the player by the harbor, out of uniform.
"Tonight. After the second watch. They've got a list, and they're starting at the east end." #speaker:ring_soldier #tone:low, quick
"I didn't tell you. I don't like you that much." #speaker:ring_soldier #tone:gruff, leaving
-> DONE
=== kd_night ===
// Night. Torches in the east end. Doors pounded. A child crying somewhere.
"Open! In the tetrarch's name!" #speaker:soldier #tone:shouting, banging
"Zebulun the carter! Which house? Which house is Zebulun's?" #speaker:kallias #tone:impatient
~ add_clue("kd_zebulun", "Soldiers at night, asking for Zebulun the carter's house.")
-> DONE
=== kd_zebulun ===
// Zebulun's back door. The carter, a broad, frightened man, with his wife behind him.
"They're two streets away. I can hear them." #speaker:zebulun #whisper #tone:whispering, terrified
"I carried water up the ridge road for some men. Water! That's all!" #speaker:zebulun #tone:desperate
-> kd_zebulun_talk
= kd_zebulun_talk
* ["Who knew you carried water?"]
"Who knew you carried water?" #speaker:player #whisper #tone:quick
    {natan_hurt:
"Nobody! Me, my wife... and Shiphrah. She saw me on the road and asked where I was going." #speaker:zebulun #whisper #tone:bewildered
    - else:
"Nobody! Me, my wife... Judah. I fetched water past his tannery." #speaker:zebulun #whisper #tone:bewildered
    }
    -> kd_zebulun_talk
* ["Do you have somewhere to go?"]
"Do you have somewhere to go?" #speaker:player #whisper #tone:urgent
"My brother in Chorazin. If I could get past the road." #speaker:zebulun #whisper #tone:shaking
    -> kd_zebulun_talk
+ [Hide him.]
    ~ kd_choice = "hid"
"Where? Where?" #speaker:zebulun #whisper #tone:panicking
"Follow me. Don't talk." #speaker:player #whisper #tone:low, steady
// The player hides him somewhere the soldiers won't search: a cistern, a roof, a grain pit, under the nets.
-> DONE
+ [Get him out of town.]
    ~ kd_choice = "out"
"Out? Through that?" #speaker:zebulun #whisper #tone:aghast
"Through the olive groves, then the Chorazin road. Walk where I walk." #speaker:player #whisper #tone:steady
// The player leads him out through the dark, past the torches.
-> DONE
+ ["I can't help you. I'm sorry."]
"I can't help you. I'm sorry." #speaker:player #whisper #tone:pained
    ~ kd_choice = "stayed_out"
"...Then Adonai help me." #speaker:zebulun #whisper #tone:hollow
    -> DONE
=== kd_taken ===
// If Zebulun is caught, or if the player stayed out of it. The soldiers drag him into the street.
"I carried water! Water!" #speaker:zebulun #tone:screaming
"Tell it to the magistrate." #speaker:soldier #tone:bored
-> DONE
=== kd_after ===
// Dawn. The east end is quiet. People stand in their doorways.
{ kd_choice == "stayed_out": // Zebulun's wife sits in the street where they took him. Nobody goes near her.
"They took him. And you stood there." #speaker:atarah #tone:flat, empty
}
// Otherwise, Zebulun's wife catches the player's sleeve as he passes, and says nothing, and lets go.
-> END
