// Offline, engine-independent part of Terrain3D Scatter. Produce a deterministic
// clump field in metres and export in UE cm. No Godot dependency in game.
#include "scatter_core.h"
#include <cstdio>

int main() {
    struct Group {const char* label; int seed; float pitch, radius, spacing, rate;};
    Group layers[]={
        {"Myrtle", 831, .65f, 1.62f, 2.8f,.09f},
        {"Rockrose", 292, .52f, 1.45f, 2.8f,.18f},
        {"Poppy", 437, .134f, .71f, 1.88f, .28f},
        {"Yarrow", 723, .168f, .79f, 1.73f, .27f},
        {"Brome", 443, .132f, .97f, 1.46f, .62f},
        {"Reed", 223, .183f, 1.13f, 1.88f, .88f}
    };
    for (auto& g:layers) {
        sc::LayerParams l;
        l.seed=g.seed;
        l.clump_amount=.965f;
        l.clump_spacing=g.spacing;
        l.clump_radius=g.radius;
        l.clump_size_random=.31f;
        l.clump_falloff=.66f;
        l.clump_count_random=.58f;
        l.clump_center_scale=.39f;
        l.clump_shape_noise=.72f;
        for(int i=-int(13/g.pitch);i<19/g.pitch;++i)
        for(int j=-int(25/g.pitch);j<25/g.pitch;++j){
            auto hash=sc::hash_i(g.seed,i,j);
            float x=(i+sc::u01(hash,0))*g.pitch, y=(j+sc::u01(hash,1))*g.pitch;
            if(std::abs(y)<1.65f || (std::abs(y)>7 && x<7.2f)) continue;
            float density,scale;
            sc::clump_at(l,x,y,density,scale);
            if(sc::u01(hash,2)>density*g.rate) continue;
            float age=sc::u01(hash,3);
            printf("%s %.3f %.3f %.3f %.2f %.4f\n", g.label, x*100,y*100,
                   scale*(.58f+.56f*age*age),360*sc::u01(hash,4),sc::u01(hash,5));
        }
    }
}
