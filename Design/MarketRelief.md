# Capernaum · Stone and earth

The Kinneret market runs from the gate in the west to the landing in the east. The new frontages use the same eleven surveyed houses and keep the original door, shutter, awning and wall locations. At the fish counter, look down at the ruts from a low camera. Walk northeast to the nearest houses to see the wall courses and mineral streaks in side light.

## Geometry

The central lane uses an eightfold subdivision of the original ground grid. The surrounding transition triangles stitch the new vertices onto the original cell boundaries. All four outer borders still match the previous mesh. Ground motion is static. Physics and rendering both use the sculpted mesh. Keep the complete fallback geometry for collision when enabling Nanite.

The mesh reaches a maximum change of 1.05 cm above or below the old triangle planes. The same sample positions drive fragments and litter. Beyond the working strip the displacement fades to zero. The code that places people in the street still approximates the previous ground, so close views of sandals need review.

The cut stones use separate closed shapes with an irregular four-sided profile and three bands of beveled edges. Color, tangent normals and roughness come from the existing dark rock scan. The broad relief is recovered from the scan’s slope field by Fourier integration. Its depth scale is an artistic choice. These are modeled buildings using scanned material detail. They are not photogrammetric reconstructions of historical buildings.

## Surface treatment

The road bake varies the offset, orientation and scale of two scanned gravel sources. It rotates the tangent normals with the color patches and mixes them with the hoof, wheel and foot impressions. Large marks are transferred into the geometry before baking the remaining normal detail. Color, normal and roughness occupy three existing lane textures. The patch mixing costs no additional runtime texture samples.

Seven shallow deferred decals mark local spills and wet ground. Twenty-seven more run down the walls under eaves and shutters. Screen size fades distant projections. Check that a crouched player beside a stall does not pick up the projection.

The scans already in the project are credited in [the Galilee manifest](../ArtSource/sources.json) and [the market manifest](../ArtSource/Market/sources.json). No external asset downloads are required.

## Rebuild

Use a closed editor, the original source art and a private working copy. Run in order from the game root. The CPU bake needs NumPy and OpenCV. The Unreal commandlet uses the null renderer.

~~~powershell
python -B Tools/lane_rebuild.py
python -B Tools/test_lane_rebuild.py
python -B Tools/run_shore.py lane_rebuild_install.py
python -B Tools/run_shore.py lane_decal_check.py
python -B Tools/test_lane_rebuild.py --installed
python -B Tools/test_lane_soil.py
python -B Tools/test_street_finishes.py --installed
python -B Tools/test_lane_motion.py
python -B Tools/run_shore.py render_inventory.py
python -B Tools/run_shore.py market_geometry.py
python -B Tools/run_shore.py render_inventory.py
python -B Tools/run_shore.py nanite_materials.py
~~~

The bake is cached in Unreal/Saved/MarketRoad/Rebuild. The installer backs up the current level, maps, original images and surface materials in a timestamped directory under Unreal/Saved/MarketRoad. It only assigns the new meshes to Kinneret. The older levels keep their own ground and walls. The market road textures are shared with the material used by the Kinneret shoreline, which is outside the road blend.

The decal check loads an unsaved world to test the projection direction, box dimensions and material domain. The mesh checks cover edge connectivity, winding, UV area, window and door clearance, fitted fragment heights and walkable slopes. Use the installed check after the commandlet saves Kinneret to verify that each new mesh and decal is referenced.

Set Unreal’s Data Source Folder to the game root in an isolated release checkout or normalize texture sources before redistributing imported maps. The build should contain a relative ArtSource path for each map. Never commit the generated Saved folder.
