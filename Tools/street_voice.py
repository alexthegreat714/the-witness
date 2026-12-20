"""Bake the paired street conversations using Saved/VoiceEnv (CPU only).

Run this from the project with Unreal/Saved/VoiceEnv/Scripts/python Tools/street_voice.py.
Then run python Tools/run_shore.py street_voice_install.py. The WAVs are under
the .uproject so UE can store their reimport paths relative to the package.
"""
import json
from pathlib import Path
import numpy as np
import soundfile as sf
from directed_cast import cast, rate, synth
from voice_curves import curves

ROOT = Path(__file__).resolve().parents[1]
DEST = ROOT / 'Unreal/SourceAudio/Street'
FRAMES = ROOT / 'Unreal/Source/Witness/StreetVoice.inl'

# A starts, B answers, then choose ONE ending. A finishes without the player,
# B responds to the player's help, or A replies to a question.
# Roles on either side draw from the same scratch cast as the prologue.
SCENES = [
    (('Hanan', 'Hanan'), ('Fisherman', 'Clerk'), [
        ('dry', "Hold that knot. See how the twine slips?"),
        ('uneasy', "Half a night's catch went through that hole."),
        ('tender', "Here. Two turns, then pull it tight."),
        ('bargain', "That splice held. Give it another tug."),
        ('dry', "Caught on the rocks by the springs.")]),
    (('Miriam', 'Miriam'), ('Merchant', 'Trader'), [
        ('stern', "Take your thumb off the scale."),
        ('protest', "It's the wind. Look at the awning!"),
        ('dry', "Then we'll weigh it in the shade."),
        ('uneasy', "All right. Another copper for the basket."),
        ('bargain', "Four for the lot, if he weighs it fair.")]),
    (('Eleazar', 'Eleazar'), ('Traveler', 'Road'), [
        ('hushed', "Don't turn around. Were you followed?"),
        ('uneasy', "Two riders. I lost them in the reeds."),
        ('hushed', "Leave the bundle. Go by the back lane."),
        ('hushed', "You've bought us time. I'll take the long road."),
        ('hushed', "Men from the court. Keep your head down.")]),
    (('Tamar', 'Tamar'), ('Neighbor', 'Baker'), [
        ('uneasy', "I only let go for a moment!"),
        ('tender', "Little hoofprints. Here, beside the jar."),
        ('urgency', "There! She's gone round the corner!"),
        ('tender', "You found her trail! Come on, little one."),
        ('uneasy', "My lamb. She comes when I whistle.")]),
    (('Guard', 'Guard'), ('Boatman', 'Simon'), [
        ('stern', "Up with those baskets. All of them."),
        ('protest', "We paid at the booth. There's the seal."),
        ('dry', "Fish and more fish. Move along."),
        ('tender', "Thanks. My back's been bad all week."),
        ('stern', "A blade went missing from the guardhouse.")]),
    (('Teacher', 'Menahem'), ('Student', 'Cook'), [
        ('dry', "Would you leave him feverish until sundown?"),
        ('uneasy', "No. But what can I carry on the Sabbath?"),
        ('tender', "Sit by his bed. He knows your voice."),
        ('tender', "Stay with him a little. I'll fetch his mother."),
        ('dry', "We rest today. His fever doesn't.")]),
    (('Widow', 'Widow'), ('Fish seller', 'Salter'), [
        ('uneasy', "Could you cut me a smaller piece?"),
        ('dry', "Even the tail costs a copper."),
        ('hushed', "Keep it for me. I'll come back."),
        ('tender', "That covers it. Here, take the whole fish."),
        ('tender', "My grandson. He saved me half his bread.")]),
    (('Merchant', 'Trader'), ('Porter', 'Guard'), [
        ('urgency', "Easy with those jars! They're from Magdala."),
        ('protest', "Then give me a hand with the last two."),
        ('dry', "All right. You take the handles."),
        ('bargain', "There. All ashore, and not a crack."),
        ('dry', "A headwind all the way. We had to row.")]),
    (('Clerk', 'Clerk'), ('Debtor', 'Simon'), [
        ('stern', "Three marks. That's three days you owe."),
        ('protest', "That last mark's a split in the wood!"),
        ('uneasy', "I'll put it to my father tonight."),
        ('bargain', "Two, just as I told you. Thank you."),
        ('hushed', "His boat's been ashore since the storm.")]),
    (('Boy', 'Boy'), ('Girl', 'Tamar'), [
        ('urgency', "Catch the rope! It's slipping!"),
        ('uneasy', "I can't reach it from here!"),
        ('bargain', "Got it! Don't tell Father."),
        ('tender', "Show me how you tied that knot!"),
        ('dry', "We were looking for crabs under the boat.")]),
    (('Traveler', 'Wounded'), ('Carter', 'Cook'), [
        ('hushed', "Slow down. It's bleeding again."),
        ('uneasy', "Hold still. I need a strip of cloth."),
        ('hushed', "Use the hem of my tunic."),
        ('tender', "That's stopped it. Help him onto the cart."),
        ('hushed', "Just past the bend. Loose stones.")]),
    (('Pilgrim', 'Captain'), ('Traveler', 'Trader'), [
        ('dry', "You went all that way to hear one man?"),
        ('tender', "I went to listen. I came home soaking wet."),
        ('bargain', "Next time, take me with you."),
        ('tender', "Thank you. I'd forgotten how thirsty I was."),
        ('dry', "They call him John. He baptizes in the Jordan.")]),
    (('Salter', 'Salter'), ('Fish seller', 'Baker'), [
        ('uneasy', "Where's the last sack of salt?"),
        ('protest', "I left three beside the vats."),
        ('stern', "Cover the fish. I'll check the dock."),
        ('bargain', "Under the sail! How did I miss that?"),
        ('dry', "The mule train was a day late.")]),
    (('Guard', 'Guard'), ('Builder', 'Road'), [
        ('stern', "That stone's blocking the gate."),
        ('protest', "Then lend me a shoulder."),
        ('dry', "I'll fetch a lever from the yard."),
        ('bargain', "That's clear. Mind your toes."),
        ('dry', "New paving for the road to the palace.")]),
    (('Grower', 'Simon'), ('Traveler', 'Caller'), [
        ('uneasy', "The lower vines haven't had a drop."),
        ('dry', "There's a mat of leaves in the channel."),
        ('dry', "I'll get a rake. Watch the water."),
        ('tender', "Look at it run! Right down to the roots."),
        ('dry', "A spring up the hill. Even in summer.")]),
]


def bake():
    render = synth()
    DEST.mkdir(exist_ok=True, parents=True)
    cues = {}
    samples = []
    rows = []
    assert len(SCENES) == 15
    for scene, (first, second, lines) in enumerate(SCENES):
        assert len(lines) == 5
        for line, (note, words) in enumerate(lines):
            label, actor = (first, second)[line % 2]
            key = f'Street{scene:02}_{line}'
            raw, phones = render(actor, words, note)
            wav = np.pad(raw, (720, 1800))
            seconds = len(wav) / rate
            assert 0.5 < seconds < 6.0 and abs(wav).max() < .9
            pose = curves(dict(actor=actor, start=.03, end=.03 + len(raw)/rate,
                               delivery=note, phones=phones), raw)
            assert pose[:, 0].max() > 16
            sf.write(DEST / (key + '.wav'), wav, rate, subtype='PCM_16')
            cues[key] = dict(actor=label, cast=actor, voice=cast[actor][0], delivery=note,
                             text=words, seconds=round(seconds, 5))
            rows.append(f'    {{TEXT("{key}"),TEXT("{label}"),TEXT({json.dumps(words)}),'
                        f'{seconds:.5f}f,{len(samples)},{len(pose)}}},')
            samples.extend(pose.tolist())
            print(key, label, f'{seconds:.2f}', words, flush=True)

    (DEST/'cast.json').write_text(json.dumps(cues, indent=2) + '\n')
    code = ['// Generated by Tools/street_voice.py. Five lines per encounter, 60 Hz.',
            'static const FStreetCue Lines[]={', *rows, '};',
            'static const int8 Poses[][5]={']
    code.extend(''.join('{' + ','.join(map(str, row)) + '},' for row in samples[i:i+10])
                for i in range(0, len(samples), 10))
    FRAMES.write_text('\n'.join([*code, '};']) + '\n')
    print('Checked', len(cues), 'lines,', len(samples), 'animation samples')


if __name__ == '__main__':
    bake()
