# The Witness

**Capernaum, AD 27.** You are seventeen. Your family has one fishing boat, a growing debt and a wounded stranger tangled in the nets. Your father wants to tell the elders. Your brother knows the man's name and wants you to keep quiet.

[Play the alpha](https://alex-blythe.com/games/witness/) · [Watch the market scene in 1080p](https://media.githubusercontent.com/media/alexthegreat714/the-witness/main/Captures/The-Witness-Market-Performances.mp4) · [Build from source](SETUP.md)

![A buyer at the Capernaum fish market in the Unreal Engine alpha](Captures/20261214-134905/view0391.png)

## Start at the lake

Choose **1** for the fisherman's son, then pick a name and byname. Move with **WASD**, look with the mouse and press **E** to interact. Open the journal with **J**. On a phone, turn the screen sideways and use the [touch controls](Design/SkyPlay.md).

Follow the catch from the lake to the scales. Decide what to charge a widow, bargain with a buyer from Magdala and watch the clerk enter your family's debt. Your choices shape who trusts you when the soldiers arrive.

## Inside the alpha

The Unreal Engine 5.9 project includes a walkable opening and a journey to the Jordan. Seven other origins and the later acts use interactive story scenes. The design documents also describe places and missions still in development.

- [The fisherman's son](FISHERMAN.md) follows the first five missions.
- [Western Galilee](WESTERN-GALILEE.md) and [the Jordan](JORDAN.md) cover the playable routes.
- [Story](STORY.md) introduces the eight origins and the larger campaign.
- [Development notes](BUILD_NOTES.md) cover the environment, character work and earlier prototypes.
- [Sources and credits](REFERENCES.md) list references and third-party materials.

## Run the project locally

Install **Git LFS** before cloning so the maps, characters and recordings download with the code. See [setup](SETUP.md) for the Windows build and optional audio generation.

~~~powershell
git lfs install
git clone https://github.com/alexthegreat714/the-witness.git
cd the-witness
git lfs fsck
~~~

Open [Witness.uproject](Unreal/Witness.uproject) in Unreal Engine 5.9. For a quick look without the editor, open [Market-Performances.html](Captures/Market-Performances.html) in the cloned folder to watch the scene and compare five character close-ups.
