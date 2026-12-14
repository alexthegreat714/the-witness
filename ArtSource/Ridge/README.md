# Eastern shore

Three continuous meshes represent the shoreline, the broken hills and a high plateau. Their centres are roughly 385 m, 718 m and 1,250 m from the village. These are compressed scenic distances. The terrain, groves and buildings are original procedural scenery for the game, with no real elevation survey or satellite imagery.

Each range uses a 4,096 × 256 wraparound color map, tangent detail normals and a roughness map. The angular grid has extra resolution facing the harbor. Higher slopes expose rock beds, scrub follows runoff channels, and relief above the alluvial shelf catches the light. A single fourth mesh gathers tree crowns and courtyard roofs along the water. Their roots and foundations use barycentric samples of the actual terrain triangles.

The two highest ranges mix surface color with a second sample projected by elevation and angle around the bay. This breaks up streaks where the terrain map stretches over steep cuts. Detail normals fade in strength on the higher ranges.

To reproduce the inputs from the project root, run `python Tools/ridge_source.py` with NumPy, SciPy and Pillow, then `python Tools/ridge_pass.py` to check the geometry. The little-endian binary layout is 52 rows of 2,049 samples, with four 32-bit floats per sample for X, Y, Z in centimetres and normalized vegetation cover. The last column closes the seam.

In Unreal Python with FirstCatch/Kinneret loaded, call `ridge_pass.apply()` and let the caller save the completed level. Existing mesh and texture assets are reused. For a different terrain seed, use a new output package path in the installer so Unreal loads the new geometry and maps together. The distant landscape has no gameplay collisions.
