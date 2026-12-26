# Capernaum character pass

The two net workers use a fixed-length upper arm and radius. The baked motion keeps the palm close to the direction of the radius and varies the grip of the three free fingers. Each twine leader starts between an index pad and a thumb pad. Its first eye moves the falling net beyond the fingers. Rows and columns meet at shared knot positions. The hand, shirt and strands all use the same two motion harmonics, including pauses and partial reaches.

The measured grip describes the center of the twine relative to two surface vertices. It does not test every finger for penetration or simulate the net against water, the boat or other people.

## Surface and cloth controls

Fourteen skin materials share the Burley profile in `/Game/FirstCatch/Finish/People/Surfaces/SSP_GalileeSkin`. The mouth and eyelid mask keeps narrow features sharp. The three linen materials use the cloth shading model with dye-dependent fuzz. Hair ribbons use a filtered sheen and directional roughness, and the shared calf and rope slot limits anisotropy to its hair islands.

| Setting | Diffusion | Street hem |
| --- | --- | --- |
| Balanced | Disabled | Existing walk and fold offsets |
| High | Half resolution | Four constraint passes per 120 Hz substep |
| Ultra | Full resolution | Seven constraint passes per 120 Hz substep |

The particle panel affects selected street residents. It drives two offsets below the waist. The other garment motion remains authored. The playable faces and brows still use the existing meshes. Only assembled, successfully tested heads can replace them.

## Rebuild only after changing the sources

From the game directory, rebuild the matched hand, cloth and net banks, then update their existing Unreal assets and material graphs.

~~~powershell
python -B Tools/net_grip.py
python -B Tools/run_shore.py cast_detail_install.py
~~~

## Read-only regression checks

~~~powershell
python -B Tools/test_net_grip.py
python -B Tools/test_cast_surfaces.py
python -B Tools/resident_joint_test.py
python -B Tools/test_resident_actions.py
python -B Tools/test_resident_stance.py
python -B Tools/test_merchant_gestures.py
python -B Tools/test_face_performance.py
python -B Tools/test_resident_likeness.py
python -B Tools/market_groom_test.py
python -B Tools/test_street_mocap.py
python -B Tools/run_shore.py cast_detail_check.py
~~~

The contact check samples two people, both hands, 96 phases and four motion amplitudes through the pose and rib deformation math. The material test uses the Windows SDK shader compiler. The last command opens a fresh Unreal commandlet with the null renderer and checks the saved graph connections, profile, level references and triangle counts. The tests cannot grade rendered appearance. Inspect the net at the landing from both sides and compare the market faces in direct and indirect light before judging the effect.
