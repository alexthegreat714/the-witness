# Lake speech

The Lake cast's close facial rigs use the Ink caption clock and English
pronunciation. A per-face track is built once per new line. Stressed vowel
nuclei last longer, diphthongs resolve to a second lip shape, and punctuation
reserves quiet frames. The MetaHuman jaw, purse, stretch, lip pressure and
lower lip-to-teeth controls share that track. Blinks, gaze, cheek motion and
the shopkeeper's effort expression stay independent. Whispers reduce opening
and spreading. In dialogue, only a rig bound to the speaking role moves its
mouth. After a skip or player choice the muscles relax toward rest.

These are estimated performances. Lake continues to use subtitles. The
earlier campaign's voice takes have different words, and the shipped table
has no recorded takes. This pass does not require a facial model, voice
service or network connection during play.

## Rebuild and test

From the project root, run the following with Python 3. The first command
downloads a pinned dictionary into the system temp folder if missing,
verifies its SHA-256 and checks the baked file. For an offline build, pass
the pinned file with --dictionary. Rebuild with --check omitted after
editing the Ink source or names.txt. The test uses the default cache and a
C++20 compiler. On Windows it invokes the local MSVC x64 toolchain.

    python Tools/LakeSpeech/bake.py --fetch --check
    python Tools/LakeSpeech/test_bake.py

The source is [CMUdict](https://github.com/cmusphinx/cmudict/tree/74790861f652b15e4ac49015a90074ad62a27690).
Keep LICENSE-CMUdict.txt with the code and any distribution. Tools/pack_lake.py
includes it in the Windows archive. Pronunciations in names.txt are editorial
choices for this English-language performance. Unlisted words fall back to
subtle syllable pulses. The test checks the cast vocabulary, validates the
mouth curves against the local skeleton when available, and compiles the
game's C++ sampler with synthetic test-only weights in an isolated folder.

## Optional recorded animation

When matching performances become available, export an Audio2Face ARKit-style
blendshape JSON file for each take. Use the facsNames, numFrames and weightMat
layout shown in the [NVIDIA weight export example](https://forums.developer.nvidia.com/t/audio2face-script-maya-json/212163).
The SDK's raw tensors must be serialized to this format before import.
Place a JSON list like this next to the weights files.

    [
      {"speaker":"hanan", "caption":"Not that one. No fins, no scales. Back in the water.",
       "fps":60, "weights":"hanan-fish.json"}
    ]

    python Tools/LakeSpeech/bake.py --takes path/to/takes.json

Each take is keyed by speaker and the exact caption, ignoring its outer
double quotes. Lower face only. The importer requires jawOpen, uses
mouthPucker, mouthFunnel, mouthClose, mouthPressLeft/Right, mouthStretchLeft/Right
and mouthRollLower when present. Curves interpolate at the supplied sample
rate. Original subtitle timing is preserved and overly long takes are
rejected. The animation importer does not schedule audio playback.
Keep the manifest with any matching takes and pass it on future builds.
