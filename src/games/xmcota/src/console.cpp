// SPDX-License-Identifier: GPL-3.0-only
//
// X-Men: Children of the Atom: what the console menu (runtime/console.h, port/console.h) needs to know of the game. Found
// by running it: the show with a coin put in, the character choice with its sounds traced.
#include "start_button.h"
#include "console.h"
#include "alternative.h"
#include "battle.h"
#include "xmcota.h"

#include "machine.h"

#include <cstring>

namespace cps2recomp {

namespace {
    using namespace xmcota;

    // The object tiles of the game's letters: small ones by their ASCII code, and the square ones of its rankings
    constexpr uint32_t kSmall = 0x16000, kLetters = 0x16400, kDigits = 0x16440;
    // The sounds of the character choice (the queue's requests as it asks for them): the cursor, a character taken; and a coin's
    constexpr uint8_t kSounds[] = {0x71, 0x73, 0x70};
    constexpr uint32_t kDifficulty = 0xFFEDB4;

    void Request(uint16_t code, uint32_t with) {
        const uint16_t at = Ram16(kSoundQueueEnd) & kSoundQueueMask;
        SetRam32(kSoundQueue + at, code);
        SetRam32(kSoundQueue + at + 4, with);
        SetRam32(kSoundQueue + at + 8, 0);
        SetRam32(kSoundQueue + at + 12, 0);
        SetRam16(kSoundQueueEnd, static_cast<uint16_t>((at + 0x10) & kSoundQueueMask));
    }

    uint32_t Glyph(int font, char c) {
        if (c <= ' ' || c > '~') {
            return 0;
        }
        if (font == 0) {
            return kSmall + static_cast<uint8_t>(c);
        }
        if (c >= 'a' && c <= 'z') {
            c = static_cast<char>(c - 32);
        }
        if (font != 1) {
            return 0;
        }
        if (c >= 'A' && c <= 'Z') {
            return kLetters + static_cast<uint32_t>(c - 'A');
        }
        if (c >= '0' && c <= '9') {
            return kDigits + static_cast<uint32_t>(c - '0');
        }
        return c == '!' ? kLetters + 0x1A : c == '?' ? kLetters + 0x1B : c == '.' ? kLetters + 0x1D : c == '-' ? kDigits + 0x0F : c == '/' ? kDigits + 0x10 : 0;
    }
    // Their pens: a ramp from 0 to 5, and their dark edge above it
    int Pen(int font, int pen) {
        return pen <= 5 ? pen : font == 0 ? 6 : 7;
    }
    // (the colours the rankings give them)
    constexpr uint32_t kGold[10] = {0xFFFF22, 0xFFEE55, 0xFFCC55, 0xFFBB44, 0xFFAA22, 0xFFAA11, 0x111111, 0x111111, 0x111111, 0x111111};

    // "FREE PLAY", "INSERT COIN" and the title's lines say PRESS START, and the credits are not counted: the words are
    // data in the program ROM, each ending with @, changed in the copy the game reads
    void Words(bool ours) {
        static const struct {
            const char *was, *is;
        } kWords[] = {
            {" FREE PLAY@ ", "PRESS START@"},
            {"    INSERT COIN@", "    PRESS START@"},
            {"  INSERT COIN@", "  PRESS START@"},
            {"INSERT COIN@", "PRESS START@"},
            {"     INSERT COIN     @", "     PRESS START     @"},
            {"  INSERT COIN  @", "  PRESS START  @"},
            {"PUSH START BUTTON@", "   PRESS START   @"},
            {"PRESS 1 OR 2 START BUTTON@", "       PRESS START       @"},
            {" PRESS 1P START BUTTON@", "      PRESS START     @"},
            {" PRESS 2P START BUTTON@", "      PRESS START     @"},
            {"CREDIT  X@", "         @"},
            {"CREDITS X@", "         @"},
            {"Ver. 3.00\\", "         \\"}, // (the title's)
        };
        static constexpr uint32_t kWhere[][2] = {{0x6B600, 0x6BF00}, {0x74D30, 0x74D50}}; // (where the program keeps them)
        struct Change {
            uint32_t at;
            size_t size;
            uint8_t was[2][32], is[32];
        };
        static std::vector<Change> changes;
        static bool found = false, now = false;
        if (!found) {
            found = true;
            for (const auto &word : kWords) {
                const size_t size = strlen(word.was);
                for (const auto &where : kWhere) {
                    for (uint32_t at = where[0]; at + size < where[1]; at++) {
                        if (memcmp(Program(at), word.was, size) == 0 &&
                            std::none_of(changes.begin(), changes.end(), [&](const Change &c) { return at >= c.at && at < c.at + c.size; })) {
                            Change c = {at, size, {}, {}};
                            memcpy(c.was[0], Program(at), size);
                            memcpy(c.was[1], ProgramOpcodes(at), size);
                            memcpy(c.is, word.is, size);
                            changes.push_back(c);
                        }
                    }
                }
            }
        }
        if (ours != now) {
            now = ours;
            for (const Change &c : changes) {
                memcpy(Program(c.at), ours ? c.is : c.was[0], c.size);
            }
        }
    }

    // The panel's large words are objects, a word each, all as wide: its PRESS START in place of FREE PLAY and INSERT COIN
    void PanelWords(uint16_t *list, int &last) {
        PressStartButton(list, last, kSmall);
        constexpr uint16_t kInsertCoin = 0x61C4, kFreePlay = 0x61E0, kPressStart = 0x61F7; // (of the second 65,536 tiles)
        // (a survival's other side is the computer's, which the game takes to be a player who has gone: nobody is asked to
        // go on, nor to come in. GAME OVER, these three, JOIN IN, CONTINUE and its count)
        const bool alone = SurvivalOn();
        for (int n = 0; n <= last; n += 4) {
            const uint16_t tile = list[n + 2];
            if ((list[n + 1] & 0x6000) != 0x2000) {
                continue;
            }
            if (alone && ((tile >= 0x61B8 && tile <= 0x61BF) || (tile >= 0x61C4 && tile <= 0x61CB) || (tile >= 0x61E0 && tile <= 0x61ED) ||
                          (tile >= 0x61F0 && tile <= 0x61FE) || (tile >= 0x65AC && tile <= 0x65EE && (tile & 0x0F) >= 0x0C))) {
                list[n + 1] = static_cast<uint16_t>((list[n + 1] & 0xFC00) | 0x100); // (under the picture)
            } else if ((tile == kFreePlay || tile == kInsertCoin) && !(list[n + 3] & 0xF000)) {
                list[n + 2] = kPressStart;
            }
        }
    }

    ConsoleGame g_console;
} // namespace

void ConsoleBeforeFrame(Machine &machine) {
    const bool on = FeatureOn("console_menu") && !OnlinePlay();
    Words(on);
    machine.video.objectsTaken = on ? PanelWords : nullptr;
    // (the title that waits for Start: the count of credits is not drawn, nor its other words under the menu)
    static constexpr auto kCount = [](uint32_t tile, uint16_t) { return tile >= kSmall + '0' && tile <= kSmall + '9'; };
    static constexpr auto kAllWords = [](uint32_t tile, uint16_t) { return tile > kSmall && tile < kSmall + 0x80; };
    static bool mine = false;
    const bool hide = on && g_console.coinsNeeded && g_console.coinTitle();
    if (hide) {
        machine.video.hideObject = g_console.menuShown ? +kAllWords : +kCount;
    } else if (mine) {
        machine.video.hideObject = nullptr;
    }
    mine = hide;
}

void RegisterConsole() {
    ConsoleGame &c = g_console;
    c.booted = [] { return Ram16(kSoundQueueEnd) != 0 || Ram8(kShowScene) != 0; };
    c.playing = [] { return Ram8(kPlaying) != 0; };
    c.playersIn = [] { return static_cast<int>(Ram8(kPlayersIn) & 3); };
    c.coinTitle = [] { return Ram8(kPlaying) == 0 && Ram8(kCredits) != 0; };
    c.fighting = [] { return Ram8(kPlaying) != 0 && Ram16(kGameStep) == kGameMatch && Ram8(kFight) == kFighting; };
    c.versusOver = [] { return Ram8(kPlaying) != 0 && Ram16(kGameStep) != kGameMatch && (Ram8(kPlayersIn) & 3) != 3; };
    c.credits = [](int count) { SetRam8(kCredits, static_cast<uint8_t>(count)); };
    // (the stages' order is taken from the random numbers when a game begins; 001332: those)
    c.shuffle = [](uint32_t with) { SetRam16(0xFF4BA8, static_cast<uint16_t>((with * 40503u >> 4) | 1)); };
    c.glyph = Glyph;
    c.pen = Pen;
    c.gold = kGold;
    c.sound = [](Machine &, ConsoleGame::Sound sound) { Request(kSounds[sound], 0x1000); };
    c.tune = [](Machine &, int code) {
        Request(0xFF05, 0);
        if (code) {
            Request(static_cast<uint16_t>(code), 0);
        }
    };
    // (a round has its stage's tune, 07 on, each a character's own; Akuma has none)
    c.characterTune = [](int character) { return character >= 0 && character < kStages ? 0x07 + character : 0; };
    // (0008EA: the queue's oldest request written to the sound CPU's memory, if it has taken the last)
    c.forgetSounds = [] { SetRam16(0xFF4BFC, Ram16(kSoundQueueEnd)); };
    c.soundsAsked = [] { return Ram16(kSoundQueueEnd); };
    c.forgetSoundsFrom = [](uint16_t end) {
        const int next = Ram16(0xFF4BFC), now = Ram16(kSoundQueueEnd);
        // (one of them may have been handed over already: then up to there)
        const bool past = ((next - end) & kSoundQueueMask) <= ((now - end) & kSoundQueueMask);
        SetRam16(kSoundQueueEnd, past ? static_cast<uint16_t>(next) : end);
    };
    c.soundWhileStopped = [](Machine &machine) {
        constexpr uint32_t kNext = 0xFF4BFC;
        static constexpr uint8_t kPlaces[12] = {0x07, 0x09, 0x01, 0x03, 0x05, 0x0D, 0x0F, 0x11, 0x17, 0x19, 0x13, 0x15};
        const uint16_t at = Ram16(kNext);
        if (at == Ram16(kSoundQueueEnd) || machine.Read8(0x61801F) != 0xFF) {
            return;
        }
        for (uint32_t n = 0; n < 12; n++) {
            machine.Write8(0x618000 + kPlaces[n], Ram8(kSoundQueue + at + n));
        }
        SetRam16(kNext, static_cast<uint16_t>((at + 0x10) & kSoundQueueMask));
        machine.Write8(0x61801F, 0);
    };
    c.difficulty = [](int level) { SetRam8(kDifficulty, static_cast<uint8_t>(level)); };
    c.speeds = 0; // (the game has one)
    c.speedSetting = [](int) {};
    c.speed = [] { return 0; };
    c.setSpeed = [](int) {};
    c.difficultyAsSet = 4;
    c.health = [](int player) { return Ram8(Player(player) + kCharacter + 1) * 0x1000 + static_cast<int16_t>(Ram16(Player(player) + kHealth)); };
    c.survival = c.hiddenCharacters = true;
    TheGame().console = &g_console;
    TheGame().features.push_back({"console_menu", "Game", "Console menu",
                                  "The game as on a home console: Start puts a coin in and shows the title, Start again opens a menu "
                                  "(Arcade, Versus, Survival, Training, Colour edit, Option), and Start in a fight pauses it.",
                                  kFeatureEnhanced});
}

} // namespace cps2recomp
