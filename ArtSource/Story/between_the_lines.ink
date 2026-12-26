// ACT 1 MAIN MISSION (law road): BETWEEN THE LINES
// Starts when the player finds Yair eating alone on the shore in the evening.
// Uses player_name, ezra_alive and gave_menahem_tablet. The player still has Ezra's tablet only if Ezra wasn't found in Mission 2 and he didn't give it to Menahem.
VAR btl_choice = ""
VAR btl_woke_guards = false
VAR btl_seen = false

=== btl_start ===
// Evening on the shore. Yair sits alone on an upturned basket.
{
- ezra_alive && not gave_menahem_tablet && nq_choice != "sold" && nq_choice != "run":
    // The player shows him Ezra's wax tablet.
    "Where did you get this?" #speaker:yair #tone:startled, low
    "That's my father's hand. Those are his sevens. Nobody else makes them like that." #speaker:yair #tone:shaken, quiet
    "These are the real amounts. The ones he took. Not the ones he wrote in the scrolls." #speaker:yair #tone:barely audible
- else:
    // The tablet is gone, but the player tells him what was on it.
    "Greek numbers and the booth's mark? On a wax tablet?" #speaker:yair #tone:startled, low
    "Then someone copied my father's private count. The real one. Not the one in the scrolls." #speaker:yair #tone:shaken, quiet
}
"There are two sets of numbers, {player_name}. There always have been." #speaker:yair #tone:ashamed, steady
~ add_clue("btl_two_books", "Yair: his father keeps two sets of numbers. The real amounts he takes, and the ones he writes in the account scrolls.")
-> btl_start_talk

= btl_start_talk
* ["Why are you telling me this?"]
    "Why are you telling me this?" #speaker:player #tone:suspicious
    "Because I eat alone on a beach every night, and you're the first person who sat down." #speaker:yair #tone:wry, sad
    -> btl_start_talk
* ["How long has he been doing it?"]
    "How long has he been doing it?" #speaker:player #tone:low
    "Since before I could write. I've been copying out his false scrolls since I was twelve." #speaker:yair #tone:ashamed
    -> btl_start_talk
* ["Does he know you know?"]
    "Does he know you know?" #speaker:player #tone:careful
    "He thinks I can't count past my fingers. He likes it that way." #speaker:yair #tone:bitter
    -> btl_start_talk
* ["What happens to you if he's caught?"]
    "What happens to you if he's caught?" #speaker:player #tone:quiet
    "...I don't know. I try not to think about it." #speaker:yair #tone:very quiet
    -> btl_start_talk
+ ["So what do we do?"]
    "So what do we do?" #speaker:player #tone:steady
    -> btl_plan

=== btl_plan ===
"The ledger sleeps at the storehouse, in the records room. His men sleep in the room next to it." #speaker:yair #tone:low, thinking
"If you want the truth in writing, it has to be tonight. Before he moves the scrolls for the convoy." #speaker:yair #tone:urgent, quiet
-> btl_plan_talk

= btl_plan_talk
* ["How do we get in?"]
    "How do we get in?" #speaker:player #tone:practical
    "With a key. I'm the one who locks up." #speaker:yair #tone:dry, nervous
    -> btl_plan_talk
* ["Who's sleeping next door?"]
    "Who's sleeping next door?" #speaker:player #tone:wary
    "Two of his men. One drinks, and one doesn't. Pray it's the one who drinks who wakes." #speaker:yair #tone:grim humor
    -> btl_plan_talk
* ["Why not just take the scrolls? All of them."]
    "Why not just take the scrolls? All of them." #speaker:player #tone:bold
    "Then he knows by morning, and the first man he asks is me." #speaker:yair #tone:frightened, firm
    -> btl_plan_talk
+ [Decide.]
    -> btl_plan_choose

= btl_plan_choose
+ ["We copy it. Every column. Then it's proof."]
    "We copy it. Every column. Then it's proof." #speaker:player #tone:determined
    ~ btl_choice = "copy"
    "Copying takes all night." #speaker:yair #tone:nervous
+ ["We change it. Put the true numbers back."]
    "We change it. Put the true numbers back." #speaker:player #tone:low, decided
    ~ btl_choice = "alter"
    "...He'd never know which column. Not for a while." #speaker:yair #tone:scared, tempted
+ ["No. I won't put you in danger, Yair."]
    "No. I won't put you in danger, Yair." #speaker:player #tone:gentle, firm
    "...Then I'll be here tomorrow night. Eating alone. In case you change your mind." #speaker:yair #tone:quiet, disappointed
    -> END
- "After the second watch. Bring nothing that rattles." #speaker:yair #tone:serious, quiet
-> DONE

=== btl_storehouse ===
// Night. The records room at Avtalion's storehouse. One lamp, shuttered to a slit. Through the wall, men snoring.
"Mind the boards by the door. The third one creaks." #speaker:yair #whisper #tone:tense
-> DONE

=== btl_lamp ===
// The player has to move only where it's quiet. The guards wake only if he makes a noise.
{shuffle:
- "Hold the lamp lower. Lower. There." #speaker:yair #whisper #tone:focused
- "This column. Look. Twenty here, and thirty-two in the scroll." #speaker:yair #whisper #tone:bitter, quiet
- "Shh. ...He's turning over. Wait." #speaker:yair #whisper #tone:frozen, holding his breath
}
-> DONE

=== btl_close_call ===
// Partway through. The snoring through the wall stops.
"...Stopped. He's stopped." #speaker:yair #whisper #tone:terrified
* [Freeze.]
    // Long seconds. The snoring starts again.
* [Snuff the lamp.]
    // Total dark. A cough through the wall, then the snoring again.
    "...You can light it again. Slowly." #speaker:yair #whisper #tone:shaky
* ["Keep writing. Quietly."]
    "Keep writing. Quietly." #speaker:player #whisper #tone:calm
    "You're mad." #speaker:yair #whisper #tone:half laughing, scared
- -> DONE

=== btl_done ===
// The last column.
{ btl_choice == "copy":
    "That's all of it. Every column." #speaker:yair #whisper #tone:exhausted, shaking
    ~ add_clue("btl_copy", "A copy of Avtalion's ledger, in Yair's hand: the amounts written in his scrolls, beside the amounts actually owed.")
- else:
    "Done. The true numbers, in his own scrolls." #speaker:yair #whisper #tone:exhausted, shaking
}
-> btl_done_talk

= btl_done_talk
* {btl_choice == "copy"} ["Where will you hide the copy?"]
    "Where will you hide the copy?" #speaker:player #whisper #tone:low
    "In my mother's basket of loom weights. He hasn't touched anything of hers since she died." #speaker:yair #whisper #tone:quiet
    -> btl_done_talk
* ["Will you be all right?"]
    "Will you be all right?" #speaker:player #whisper #tone:concerned
    "Ask me in the morning." #speaker:yair #whisper #tone:tired, wry
    -> btl_done_talk
+ [Go.]
    "Now get out before the sky gets light." #speaker:yair #whisper #tone:urgent
    -> END

=== btl_woken ===
// If the player makes a noise. Through the wall, a man stirs.
~ btl_woke_guards = true
"Who's there? Who's in the records room?" #speaker:gedaliah #tone:groggy, then alert
"Go. Out the window. Go!" #speaker:yair #whisper #tone:desperate
* [Go out the window.]
    // The player escapes. Behind him, Yair stays and lies.
    "It's only me! I couldn't sleep, I came to check the sums!" #speaker:yair #tone:loud, too bright
    -> END
* [Stay, and stand beside Yair.]
    ~ btl_seen = true
    // The door opens. Avtalion's man stands there with a club, squinting at them both.
    "He's carrying my lamp. I couldn't sleep, I came to check the sums." #speaker:yair #tone:too bright, shaking
    "At midnight? With a fisherman?" #speaker:gedaliah #tone:suspicious, sleepy
    * * ["He pays me. Badly."]
        "He pays me. Badly." #speaker:player #tone:dry, steady
        "...Ha. He pays everyone badly." #speaker:gedaliah #tone:grudging, yawning
    * * [Say nothing.]
    - - "Out. Both of you. I want to sleep." #speaker:gedaliah #tone:grumbling
    -> END
