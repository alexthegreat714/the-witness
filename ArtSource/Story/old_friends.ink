// SIDE QUEST: OLD FRIENDS (the leper)
// Starts on the Bethsaida road outside town, where Yose lives in a lean-to among the rocks.
// The game raises yose_trust as the player keeps coming back. Touching him makes the player unclean for a while (handled by the game).
VAR yose_request = ""

=== of_first ===
// A ragged figure by the road, face half covered, calls out as the player passes.
"Unclean! Unclean!" #speaker:yose #tone:hoarse, automatic
// Then, quieter:
"...{player_name}? Is that you? It's Yose. From the shore. We used to steal figs from old Zechariah." #speaker:yose #tone:unsure, hopeful
* [Walk on.]
    // He stops calling out.
    -> DONE
* [Leave some food on a rock, at a distance.]
    ~ yose_trust += 1
    "...Thank you. Adonai keep you, {player_name}." #speaker:yose #tone:grateful, from across the road
    -> DONE
* ["Yose. I remember. Sit with me a while."]
    "Yose. I remember. Sit with me a while." #speaker:player #tone:gentle
    ~ yose_trust += 2
    "You'll sit? Here? People will talk." #speaker:yose #tone:disbelieving
    "Let them." #speaker:player #tone:quiet, firm
    -> DONE
* [Take his hand.]
    ~ yose_trust += 3
    ~ touched_yose = true
    "Don't! Don't, you'll be..." #speaker:yose #tone:frightened, pulling back
    // The player doesn't let go.
    "Nobody's touched me in three years. Three years." #speaker:yose #tone:breaking down, sobbing
    -> DONE

=== of_visit ===
// Later visits. What Yose says depends on how much he trusts the player.
{ yose_trust >= 2:
    -> of_visit_close
- else:
    {shuffle:
    - "Adonai keep you, {player_name}." #speaker:yose #tone:distant, polite
    - "Thank you for the bread." #speaker:yose #tone:quiet
    }
}
-> DONE

= of_visit_close
{shuffle:
- "Remember when your brother fell off Zebedee's jetty and swore it was on purpose?" #speaker:yose #tone:laughing, fond
- "Patrol went up the Bethsaida road twice this week. Always just after the market." #speaker:yose #tone:low, sharing
- "Smugglers land at the reeds when there's no moon. Four men and a mule." #speaker:yose #tone:matter-of-fact
- "Men come out to the tombs at night sometimes. They don't think a leper counts as a witness." #speaker:yose #tone:dry, bitter
}
* ["How do you live out here?"]
    "How do you live out here?" #speaker:player #tone:quiet
    "The women at the well leave bread on the flat rock. Same rock you use. I wait till they're gone." #speaker:yose #tone:plain
    -> of_visit_close
* ["Do you hear anything about your mother?"]
    "Do you hear anything about your mother?" #speaker:player #tone:gentle
    "The women tell me, when they leave the bread. She asks about me. Every time." #speaker:yose #tone:soft, aching
    -> of_visit_close
* ["Zechariah still guards those figs, you know."]
    "Zechariah still guards those figs, you know." #speaker:player #tone:grinning
    "He's still alive? He was a hundred when we were ten!" #speaker:yose #tone:laughing, delighted
    -> of_visit_close
+ ["I'll come again."]
    "I'll come again." #speaker:player #tone:warm
    "I know. That's the strange part. I know you will." #speaker:yose #tone:quiet, wondering
    -> DONE

=== of_request ===
// When Yose trusts the player fully. He won't look up.
"My mother's dying. Hannah. In the house by the harbor. You know it." #speaker:yose #tone:very quiet, steady
"I haven't seen her face in three years. I want to see it once more before she goes." #speaker:yose #tone:pleading, ashamed to ask
"Get me into town at night. Nobody has to know." #speaker:yose #tone:desperate, low
-> of_request_talk

= of_request_talk
* ["How did it happen? The sickness."]
    "How did it happen? The sickness." #speaker:player #tone:careful
    "A sore on my arm. The priest looked at it twice. The second time, he didn't look at me." #speaker:yose #tone:flat, remembering
    -> of_request_talk
* ["Does she know you're asking?"]
    "Does she know you're asking?" #speaker:player #tone:gentle
    "No. If you say no, she never has to know I asked." #speaker:yose #tone:quiet
    -> of_request_talk
+ ["I'll get you in. Tomorrow, after dark."]
    "I'll get you in. Tomorrow, after dark." #speaker:player #tone:decided
    ~ yose_request = "sneak_in"
    "...Adonai bless you. Adonai bless you." #speaker:yose #tone:overwhelmed
    -> DONE
+ ["I'll bring her out to you."]
    "I'll bring her out to you." #speaker:player #tone:thinking, determined
    ~ yose_request = "bring_out"
    "Carry her? She can't walk. She can hardly breathe." #speaker:yose #tone:afraid, hopeful
    "Then I'll carry her." #speaker:player #tone:steady
    -> DONE
+ ["Let me think on it."]
    "Let me think on it." #speaker:player #tone:torn
    "Think. But she doesn't have long to wait for you." #speaker:yose #tone:quiet, not angry
    -> DONE
+ ["I can't, Yose. If you're seen, my family pays for it."]
    "I can't, Yose. If you're seen, my family pays for it." #speaker:player #tone:pained, honest
    ~ yose_request = "refused"
    "...I know. I knew you'd say it. I just had to ask." #speaker:yose #tone:hollow, turning away
    -> DONE

=== of_warning ===
// If the player hasn't acted yet. Yose stops him on the road.
"She won't last the month. The women say she's stopped eating." #speaker:yose #tone:urgent, frightened
-> DONE

=== of_sneak_in ===
// Night. The player has brought Yose through the dark lanes to Hannah's door.
"Imma. Imma, it's me." #speaker:yose #whisper #tone:trembling
"...Yose? My Yose?" #speaker:hannah #whisper #tone:weak, disbelieving, joy
"Don't touch me, Imma. Just look. Just let me look at you." #speaker:yose #whisper #tone:crying
// The player keeps watch at the door. A dog barks in the next lane.
* ["Someone's coming. We have to go. Now."]
    "Someone's coming. We have to go. Now." #speaker:player #whisper #tone:urgent, sorry
* [Give them one more moment.]
    "Go, my son. I've seen you. Go, before they see you too." #speaker:hannah #whisper #tone:faint, loving
- -> DONE

=== of_bring_out ===
// Night. The player carries Hannah, wrapped in a blanket, out past the last houses to the rocks by the road.
"Put me down here. Here. Where I can see him." #speaker:hannah #tone:breathless, faint
"Imma." #speaker:yose #tone:crying, kneeling at a distance
"My beautiful boy. They told me you'd gone thin. They didn't tell me you'd gone grey." #speaker:hannah #tone:gentle, smiling, weeping
// They talk until the sky starts to lighten. The player carries her home before the town wakes.
-> DONE

=== of_too_late ===
// If Hannah dies before the player helps. Yose is sitting by the road, staring at nothing.
"They buried her this morning. I heard the wailing from here." #speaker:yose #tone:flat, empty
* ["I'm sorry, Yose."]
    "I'm sorry, Yose." #speaker:player #tone:quiet
    "She asked about me. To the end, the women said. That's something." #speaker:yose #tone:hollow, holding on to it
* ["I should have come sooner."]
    "I should have come sooner." #speaker:player #tone:heavy
    "You came at all. Nobody else did." #speaker:yose #tone:tired, plain
* [Sit with him.]
    // They sit by the road while the sun goes down.
- -> DONE
