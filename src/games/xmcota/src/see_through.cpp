// SPDX-License-Identifier: GPL-3.0-only
//
// X-Men: Children of the Atom: the fighters' shadows and what the game draws as a mesh, half there (video/see_through.h). Only
// the picture: the game runs the same. The shadows are objects of colour set 06 (xmcota.h,
// kShadowSet), but so are Cyclops where the characters are chosen and the sparks of some moves: they are told by their
// tiles, ovals of one pen, 1F0A1-1F0D3. The board gives that pen a colour of each stage's (brown, violet, green, the ice's
// blue), the same for both players: half there they are black, as a shadow is, and solid the board's own.
#include "xmcota.h"

#include "machine.h"
#include "../../../video/see_through.h"

namespace cps2recomp {

void SeeThroughBeforeFrame(Machine &machine) {
    static constexpr auto kShadow = [](uint32_t tile, uint16_t attributes) {
        return (attributes & 0x1F) == xmcota::kShadowSet && tile >= 0x1F0A1 && tile <= 0x1F0D3;
    };
    machine.video.seeThroughBlack = true;
    machine.video.seeThrough = FeatureOn("soft_shadows") ? +kShadow : nullptr;
    machine.video.SetSmoothMeshes(FeatureOn("smooth_meshes"));
}

void RegisterSeeThrough() {
    // (Magneto: his rays and dots are drawn as they came, though parts of them look like a mesh)
    native_video::MeshTiles::LeftAlone() = {{0x20000, 0x23D6F}};
    // (what the life bars have lost, a piece for each pixel of it: the first ones are three dots wide, or two, or one)
    native_video::MeshTiles::KnownOnes().push_back({0x16C00, 0x16C2F, 8});
    TheGame().features.push_back({"soft_shadows", "Display", "See-through shadows",
                                  "The fighters' shadows are black and half see-through: the floor is seen under them. The board can only draw them solid, in a colour of each stage's.",
                                  kFeatureEnhanced});
    TheGame().features.push_back({"smooth_meshes", "Display", "Real transparency",
                                  "What the game draws as a mesh of dots, to look see-through, is drawn whole and really half see-through.",
                                  kFeatureEnhanced});
}

} // namespace cps2recomp
