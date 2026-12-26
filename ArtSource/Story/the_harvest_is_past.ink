// ACT 2 MAIN MISSION (close): THE HARVEST IS PAST
// The morning after One Night Only. The game sets tamar_home and hanan_recovered from what happened.
// Uses player_name, a2_road, on_tamar_out, on_boat_taken, on_records_burned, on_true_accounts.
VAR tamar_home = false
VAR hanan_recovered = false

=== hp_morning ===
// Morning. Smoke still hangs over the east end. The family house.
{ tamar_home:
    // Tamar sits at the table in her old place, with a bowl in front of her. Miriam can't stop touching her hair.
    "Eat, eat. You're all bones. What did they feed you, stones?" #speaker:miriam #tone:laughing, crying
    "Lentils." #speaker:tamar #tone:mouth full, solemn
- else:
    // Tamar's bowl is on the table. Nobody has the heart to put it away.
    "She went this morning. A cart, on the Tiberias road. I saw it go." #speaker:miriam #tone:hollow, very quiet
}
{ hanan_recovered:
    "Get me my stick. I'm going to stand at my own table this morning." #speaker:hanan #tone:stubborn, weak, proud
- else:
    "Help me sit up. I want to see. I want to see all of it." #speaker:hanan #tone:faint, determined
}
-> hp_morning_talk

= hp_morning_talk
* {tamar_home} ["Welcome home, Tamar."]
    "Welcome home, Tamar." #speaker:player #tone:soft
    "You came. You said you'd come and you came." #speaker:tamar #tone:quiet, fierce
    -> hp_morning_talk
* {not tamar_home} ["I'll find her, Imma. Tiberias isn't the end of the world."]
    "I'll find her, Imma. Tiberias isn't the end of the world." #speaker:player #tone:low, determined
    "It's the end of mine." #speaker:miriam #tone:broken
    -> hp_morning_talk
* {on_boat_taken} ["The boat's at the shore. Ours again."]
    "The boat's at the shore. Ours again." #speaker:player #tone:tired, proud
    "...She leaks." #speaker:hanan #tone:choked, smiling
    "She always did." #speaker:player #tone:laughing quietly
    -> hp_morning_talk
* ["Where's Eleazar?"]
    "Where's Eleazar?" #speaker:player #tone:uneasy
    "Behind the shed. Waiting for you. He wouldn't come in." #speaker:miriam #tone:quiet, afraid
    -> hp_morning_talk
+ [Go out behind the shed.]
    -> hp_eleazar

=== hp_eleazar ===
// Behind the salting shed. Eleazar with a bundle on his back, the same as the morning he took the player to Arbel.
"Dositheos has my name, my face, and my description in every town from here to Tiberias. I'm going to the hills." #speaker:eleazar #tone:quiet, steady
{
- a2_road == "outlaw":
    "You stood with me in the fire. I won't forget it." #speaker:eleazar #tone:fierce, proud
- a2_road == "law":
    "You did it Yoezer's way. Maybe you were right. Maybe it'll last longer than smoke." #speaker:eleazar #tone:tired, honest
- a2_road == "outcasts" && tamar_home:
    "You went for Tamar while I went after the debts. You were right. You were right and I wasn't." #speaker:eleazar #tone:rough, ashamed
- a2_road == "outcasts":
    "You went for Tamar while I went after the debts. I'm sorry she's not home." #speaker:eleazar #tone:rough, quiet
- else:
    "Whatever you did last night, you did it your way." #speaker:eleazar #tone:quiet
}
-> hp_eleazar_talk

= hp_eleazar_talk
* ["Take me with you."]
    "Take me with you." #speaker:player #tone:low
    "And leave Abba with a broken leg and Imma with nobody? No. You're the man of this house now. You were before I was." #speaker:eleazar #tone:firm, gentle
    -> hp_eleazar_talk
* ["Will I see you again?"]
    "Will I see you again?" #speaker:player #tone:quiet
    "When you least want to. That's how brothers work." #speaker:eleazar #tone:wry, eyes wet
    -> hp_eleazar_talk
* ["Say goodbye to Imma."]
    "Say goodbye to Imma." #speaker:player #tone:firm
    "I did. Last night. She held on so hard I thought I'd never get loose." #speaker:eleazar #tone:very quiet
    -> hp_eleazar_talk
+ [Embrace him.]
    // They hold on for a long moment. Then Eleazar steps back.
    "Shalom, little brother." #speaker:eleazar #tone:rough
    "Shalom." #speaker:player #whisper #tone:barely a whisper
    -> hp_end
+ ["Go, then."]
    "Go, then." #speaker:player #tone:hard, holding it in
    "...Shalom, little brother." #speaker:eleazar #tone:hurt, understanding
    -> hp_end

= hp_end

// Eleazar walks up the hill path toward Arbel and does not look back. The summer's last heat lies over the lake.
-> END
