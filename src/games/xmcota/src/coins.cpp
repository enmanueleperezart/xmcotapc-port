// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy
//
// X-Men: Children of the Atom: free play (an optional feature: the launcher's Features page and the in-game menu
// switch it).
#include "xmcota.h"
#include "console.h"

namespace cps2recomp {

namespace {
    using namespace xmcota;

    bool forced = false; // free play is on because of the feature, not the operator's settings
} // namespace

// The game has free play of its own: one of the operator's coin modes (xmcota.h). The feature leaves the operator's
// settings alone and sets what the game sets for that mode; from then on Start lets a player in without a coin and
// the title says "FREE PLAY" where it would count credits.
void CoinsFrame(Machine &) {
    if (TheGame().console && TheGame().console->coinsNeeded) {
        // (the console menu puts a coin in for the player, for the title that waits for Start: a coin a credit, whatever
        // the operator's coin mode, which the board's start sets these from: 085AAA)
        SetRam8(kFreePlay, 0);
        SetRam8(kCoinMode, 0);
        SetRam8(0xFF4BDF, 0); // (not two to start)
        SetRam16(0xFF4BE2, 0x0101);
        forced = true;
        return;
    }
    if (FeatureOn("free_play")) {
        if (!Ram8(kFreePlay)) {
            SetRam8(kFreePlay, 1);
            forced = true;
        }
    } else if (forced || (BoardKeepsFreePlay() && Ram8(kFreePlay))) {
        // Off: Start needs a coin again (the coin words are put right at the next reset). The operator's own free play
        // stays, unless the menu's Free play is the board's (game.cfg's board_free_play): then it was switched off here
        SetRam8(kFreePlay, !BoardKeepsFreePlay() && Ram8(kCoinMode) == kCoinFreePlay);
        forced = false;
    }
}

void RegisterCoins() {
    TheGame().features.push_back({"free_play", "Game", "Free play", "Start works without a coin.", kFeatureEnhanced});
}

} // namespace cps2recomp
