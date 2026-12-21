# Capernaum ground cover

A single hierarchical instanced static mesh component carries each species in the playable lane. The editor map retains the four Rev 02 beds as a fallback. The module hides those beds only after all eleven replacement batches register. The other olive, palm, reed and grove layers retain their original geometry.

| Quality | Planted stems and crowns | Draw distance by species | Moving tips |
| --- | ---: | --- | ---: |
| Balanced | 1,875 | 18–30 m | 10 m |
| High | 3,322 | 27–39 m | 15.2 m |
| Ultra | 4,963 | 35–47 m | 20.4 m |

Each tier keeps the same root positions as the one below it. New plants join in sheltered colonies, alongside exposed dry grass and on the lake margin. LOD0 uses rolled blades, ribs and cupped flowers. LOD1 and LOD2 simplify the same crowns at screen sizes 0.074 and 0.026. The compact templates in this directory contain all three geometry levels. The shader uses a fixed instance seed and normalized height for wind. Root motion is zero.

## Rebuild

Run from the game folder after the street contact and verge data are available.

~~~text
python -B Tools/market_thickets.py
python -B Tools/run_shore.py market_thickets_install.py
python -B Tools/test_market_thickets.py --installed
~~~

The first command regenerates this directory and the packed transform table in `Unreal/Source/Witness/MarketThickets.inl`. The second uses an Unreal commandlet with the null renderer and saves only the dedicated Thickets packages. Recompile the module when the transform table changes. The last command checks reproducibility, nested tier placement, mesh shape, root clearance and material bindings. When a lane bake exists the check also uses the new lane vertices. The shader functions are compiled independently when DXC is available.

The asset count and triangle checks do not measure frame rate. For visual inspection, travel from the market to the landing. Check the courtyard step, stems under the counter, the bend between the olive trees and the sedges at the waterline. Toggle the three settings in place. The log should report eleven HISM components and the count above on each change. A missing mesh leaves the existing beds visible.
