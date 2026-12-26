// ANYTIME SIDE QUEST: EVERY MAN'S DUE (the weighted measure)
// Starts at a threshing floor outside Capernaum, where the tetrarch's collectors are measuring the harvest tax.
VAR emd_way = ""

=== emd_floor ===
// A threshing floor. A farmer, Amos, pours grain into the collectors' wooden measure while a scribe counts.
"Four measures to the tetrarch. That's the tax on a field your size." #speaker:eutychos #tone:bored, official
"Four? That's five of mine, at least! I measured it myself last night!" #speaker:amos #tone:outraged
"Then your measure is wrong. Ours is the tetrarch's." #speaker:eutychos #tone:unbothered
-> emd_floor_talk

= emd_floor_talk
* ["Can I see the measure?"]
    "Can I see the measure?" #speaker:player #tone:polite
    "Look all you like. It's a measure. It measures." #speaker:eutychos #tone:yawning
    // The wood is thick at the bottom. Thicker than it needs to be.
    ~ add_clue("emd_thick", "The collectors' measure has a thick bottom. Thicker than it needs to be.")
    -> emd_floor_talk
* ["Every farm this summer says the same thing, Amos?"]
    "Every farm this summer says the same thing, Amos?" #speaker:player #tone:low
    "Every one. And nobody can prove a thing, because nobody owns a measure the tetrarch will believe." #speaker:amos #tone:bitter
    -> emd_floor_talk
* ["Who keeps the true measure?"]
    "Who keeps the true measure?" #speaker:player #tone:curious
    "The market overseer. Elnathan. The one by the scales that every merchant swears by." #speaker:amos #tone:thinking
    ~ add_clue("emd_overseer", "Elnathan, the market overseer, keeps the measure every merchant trusts.")
    -> emd_floor_talk
+ [Leave them to it, for now.]
    -> DONE

=== emd_elnathan ===
// The market. Elnathan, a fussy old man with a polished bronze measure on a chain.
"Borrow my measure? Young man, this measure has never left this stall in thirty years." #speaker:elnathan #tone:scandalized
-> emd_elnathan_talk

= emd_elnathan_talk
* ["The collectors' measure is heavier than yours."]
    "The collectors' measure is heavier than yours." #speaker:player #tone:steady
    "...Heavier? The tetrarch's own measure?" #speaker:elnathan #tone:interested despite himself
    -> emd_elnathan_talk
* ["Then come with it. Bring it yourself."]
    "Then come with it. Bring it yourself." #speaker:player #tone:persuasive
    "Leave my stall? On a market day?" #speaker:elnathan #tone:aghast
    -> emd_elnathan_talk
* ["Do you want to be the man who proved the tetrarch's collectors are thieves?"]
    "Do you want to be the man who proved the tetrarch's collectors are thieves?" #speaker:player #tone:sly
    "...I want to be the man who proved his measure was right for thirty years. Which is different. And also true." #speaker:elnathan #tone:proud, tempted
    -> emd_elnathan_talk
+ ["Please."]
    "Please." #speaker:player #tone:earnest
    "...Oh, very well. But I carry it. Nobody touches it but me." #speaker:elnathan #tone:fussy, decided
    -> DONE

=== emd_test ===
// The threshing floor. A crowd of farmers. Elnathan fills his bronze measure and pours it into the collectors' wooden one. It doesn't fill.
"One measure of mine. Look. Not even to the rim of theirs." #speaker:elnathan #tone:loud, triumphant
"A fifth more. Every measure, a fifth more!" #speaker:amos #tone:shouting
~ add_clue("emd_proof", "Elnathan's true measure, poured into the collectors' measure, didn't fill it. Theirs takes a fifth more.")
"Now, now. A small error. Wood swells." #speaker:eutychos #tone:nervous, smiling
* ["Then you'll pay back every farm a fifth of what you took. Today."]
    "Then you'll pay back every farm a fifth of what you took. Today." #speaker:player #tone:loud, for the crowd
    ~ emd_way = "public"
    "...Today?" #speaker:eutychos #tone:weak
    "Today!" #speaker:amos #tone:roaring, with the crowd
* ["Use the true measure from now on, and nobody has to tell Tiberias."]
    "Use the true measure from now on, and nobody has to tell Tiberias." #speaker:player #tone:low, to the collector
    ~ emd_way = "quiet"
    "...You're a reasonable young man." #speaker:eutychos #tone:relieved, sweating
* ["Yoezer and the elders will hear about this measure."]
    "Yoezer and the elders will hear about this measure." #speaker:player #tone:steady
    ~ emd_way = "elders"
    "Elders! The tetrarch doesn't answer to elders." #speaker:eutychos #tone:scornful
    "No. But his collectors live among them." #speaker:elnathan #tone:prim
- -> END
