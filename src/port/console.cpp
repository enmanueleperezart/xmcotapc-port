// SPDX-License-Identifier: GPL-3.0-only
// Part of cps2recomp (a change to it: a home console's menus round an arcade game). See console.h.

#include "console.h"

#include "controls.h"
#include "port.h"

#include "../fight/battle.h"
#include "../fight/colours.h"
#include "../fight/tag.h"
#include "../runtime/console_letters.h"
#include "../runtime/game.h"

#include <algorithm>
#include <cstring>
#include <utility>

namespace port {

using namespace cps2recomp;
using namespace cps2recomp::letters;

namespace {
    constexpr uint16_t kSticks = kUp | kDown | kLeft | kRight, kPunches = kPunch1 | kPunch2 | kPunch3, kKicks = kKick1 | kKick2 | kKick3;
    constexpr uint16_t kButtonsAll = kPunches | kKicks;
    constexpr int kRepeatFirst = 24, kRepeatEvery = 6; // (frames a direction is held before it goes again)

    constexpr int kCounted = 170; // (frames from a survival lost to its count: the game's own K.O. and winners first)

    // A feature with choices, one on or back (the last and the first joined)
    void Turn(const char *name, int by, int count) {
        SetFeatureValue(name, (std::clamp(FeatureSetting(name), 0, count - 1) + (by < 0 ? count - 1 : 1)) % count);
    }
    const char *OnOff(bool on) {
        return on ? "ON" : "OFF";
    }
    bool Has(const char *name) {
        return std::any_of(TheGame().features.begin(), TheGame().features.end(), [&](const Feature &f) { return !strcmp(f.name, name); });
    }
    std::string Upper(std::string text) {
        for (char &c : text) {
            c = static_cast<char>(toupper(static_cast<unsigned char>(c)));
        }
        return text;
    }

    // Button config.'s rows: the port's own actions (bindings.h, kBoundActions) by name
    struct Button {
        const char *action, *label;
    };
    constexpr Button kButtonRows[] = {{"lp", "L.PUNCH"}, {"mp", "M.PUNCH"}, {"hp", "H.PUNCH"},     {"lk", "L.KICK"},      {"mk", "M.KICK"},
                                      {"hk", "H.KICK"},  {"ppp", "ALL PUNCHES"}, {"kkk", "ALL KICKS"}, {"start", "START"}};
    constexpr int kButtonCount = static_cast<int>(std::size(kButtonRows));
    int ActionOf(const Controls &controls, int row) {
        for (int n = 0; n < controls.Actions(); n++) {
            if (!strcmp(controls.Name(n), kButtonRows[row].action)) {
                return n;
            }
        }
        return -1;
    }
    std::string ShortPad(const PadInput &input) {
        const std::string label = Controls::PadLabel(input);
        if (label == "no button") {
            return "---";
        }
        const size_t end = label.find(" (");
        std::string text = Upper(end == std::string::npos ? label : label.substr(0, end));
        return text == "LEFT STICK CLICK" ? "L3" : text == "RIGHT STICK CLICK" ? "R3" : text;
    }
} // namespace

void RegisterConsoleFeatures() {
    if (!TheGame().console) {
        return;
    }
    TheGame().features.push_back({"audio_output", "Sound", "Output", "Stereo, or both sides the same.", 0, {"Stereo", "Mono"}});
    TheGame().features.push_back({"vibration", "Game", "Vibration", "The gamepad shakes when its player's character is hit."});
}

bool Console::On(const Port &port) {
    return TheGame().console && FeatureOn("console_menu") && !port.net && !port.opt.online && !port.matches.playing &&
           port.opt.moviePlay.empty() && !port.opt.autoPlay && MultiGame().empty();
}

void Console::Play(Port &port, int sound) const {
    TheGame().console->sound(*port.machine, static_cast<ConsoleGame::Sound>(sound));
}

void Console::Go(Page page, int row) {
    m_page = page;
    m_row = row;
}

unsigned Console::Edges(const uint16_t *pads, int &player) {
    // (players 3 and 4 are there only in a game that has a place for them)
    const int people = TheGame().console->crossFever ? 4 : 2;
    uint16_t both = 0;
    for (int n = 0; n < people; n++) {
        both |= pads[n];
    }
    if (m_settle) {
        m_was = both;
        std::copy_n(pads, people, m_wasOf);
        m_settle = both != 0;
        return 0;
    }
    uint16_t pressed = both & ~m_was;
    player = 0;
    for (int n = people - 1; n >= 0; n--) {
        if (pads[n] & ~m_wasOf[n]) {
            player = n;
        }
    }
    if ((both & kSticks) && (both & kSticks) == (m_was & kSticks)) {
        if (++m_held >= kRepeatFirst && (m_held - kRepeatFirst) % kRepeatEvery == 0) {
            pressed |= both & kSticks;
            for (int n = people - 1; n >= 0; n--) {
                if (pads[n] & kSticks) {
                    player = n;
                }
            }
        }
    } else {
        m_held = 0;
    }
    m_was = both;
    std::copy_n(pads, people, m_wasOf);
    return pressed;
}

int Console::MainRow(const Port &port, Page page, Mode mode) const {
    auto *me = const_cast<Console *>(this);
    const Page now = std::exchange(me->m_page, Page::Main);
    const std::vector<Row> rows = Rows(port);
    me->m_page = now;
    for (size_t n = 0; n < rows.size(); n++) {
        if ((mode != Mode::None && rows[n].mode == mode) || (page != Page::None && rows[n].page == page)) {
            return static_cast<int>(n);
        }
    }
    return 0;
}

void Console::Teams(bool on) const {
    if (TheGame().console->crossFever) {
        static constexpr int kTeams[] = {tag::kVersus, tag::kCoop, tag::kTwoVsOne, tag::kOneVsTwo};
        SetFeatureValue(tag::kFeature, on ? kTeams[m_teams] : tag::kOff);
        SetFeature("cross_fever", on);
        if (on) {
            // (as on the Dreamcast: all choose again after a match, and Start alone is the pause's)
            SetFeatureValue("cross_fever_reselect", 1);
            SetFeatureValue("cross_fever_taunt", 1);
        }
    }
}

// A game begun, from the title that waits for Start
void Console::Begin(Port &port, Mode mode, int player) {
    m_mode = mode;
    m_gone = 0;
    m_kept.clear();
    Teams(mode == Mode::CrossFever);
    if (mode == Mode::Training || mode == Mode::Colours || mode == Mode::Survival) {
        const char *name = mode == Mode::Training ? "training_start" : mode == Mode::Survival ? "survival_start" : "colours_edit";
        Go(Page::None);
        m_ask = Ask::None;
        TheGame().console->coinsNeeded = false;
        for (size_t n = 0; n < TheGame().commands.size(); n++) {
            if (!strcmp(TheGame().commands[n].name, name)) {
                port.RunCommand(n);
            }
        }
    } else {
        Go(Page::None);
        m_ask = Ask::Start;
        m_askFrames = 0;
        TheGame().console->shuffle(static_cast<uint32_t>(port.tick));
        m_askPlayer = player;
    }
    m_settle = true;
}

// Back to the title and its menu: the board started again, unseen, a coin put in
void Console::Leave(Port &port) {
    Go(Page::None);
    m_underRow = MainRow(port, m_mode == Mode::CrossFever ? Page::Cross : Page::None, m_mode); // (the menu's row, to come back to)
    m_mode = Mode::None;
    m_ask = Ask::ToTitle;
    m_askFrames = 0;
    EndSessionFeatures();
    EndBattle();
    Teams(false);
    SetFeature("training_mode", false);
    port.EarlySettle();
    port.machine->Reset();
    SetFastForward(true);
}

std::vector<Console::Row> Console::Rows(const Port &port) const {
    const ConsoleGame &game = *TheGame().console;
    std::vector<Row> rows;
    const auto choose = [&](const char *label, std::function<void(Port &, int)> run, const char *value = "") {
        rows.push_back({label, value, -1, 0, std::move(run), true});
    };
    const auto begins = [&](const char *label, Mode mode) {
        auto *who = const_cast<Console *>(this);
        choose(label, [who, mode](Port &p, int) { who->Begin(p, mode, mode == Mode::Arcade ? std::min(who->m_askPlayer, 1) : 0); });
        rows.back().mode = mode;
    };
    const auto opens = [&](const char *label, Page page) {
        auto *who = const_cast<Console *>(this);
        choose(label, [who, page](Port &, int) { who->Go(page); });
        rows.back().page = page;
    };
    const auto choice = [&](const char *label, const char *feature, std::vector<const char *> names) {
        if (Has(feature)) {
            const int count = static_cast<int>(names.size());
            rows.push_back({label, names[static_cast<size_t>(std::clamp(FeatureSetting(feature), 0, count - 1))], -1, 0,
                            [feature, count](Port &, int by) { Turn(feature, by, count); }});
        }
    };
    const auto difficulty = [&](const char *label) {
        // (0: as the board is set, which is Normal, the second)
        const int set = FeatureSetting("board_difficulty"), level = set > 0 ? set : TheGame().console->difficultyAsSet;
        rows.push_back({label, "", level, 8, [level](Port &, int by) {
                            const int now = by < 0 ? (level > 1 ? level - 1 : 8) : level % 8 + 1;
                            SetFeatureValue("board_difficulty", now);
                            TheGame().console->difficulty(now - 1);
                        }});
    };
    const auto screenAndButtons = [&](const char *value) {
        choose("SCREEN SETUP", [this](Port &, int) {
            auto *me = const_cast<Console *>(this);
            me->m_under = m_page;
            me->m_underRow = m_row;
            me->Go(Page::Screen);
        }, value);
        choose("BUTTON CONFIG.", [this](Port &, int) {
            auto *me = const_cast<Console *>(this);
            me->m_under = m_page;
            me->m_underRow = m_row;
            me->Go(Page::Buttons);
        }, value);
    };
    auto *me = const_cast<Console *>(this);
    switch (m_page) {
    case Page::Main:
        // (in the order the Dreamcast's Marvel vs. Capcom has them)
        begins("ARCADE", Mode::Arcade);
        begins("VERSUS", Mode::Versus);
        if (game.survival) {
            begins("SURVIVAL", Mode::Survival);
        }
        begins("TRAINING", Mode::Training);
        if (game.crossFever) {
            opens("CROSS FEVER", Page::Cross);
        }
        begins("COLOR EDIT", Mode::Colours);
        opens("OPTION", Page::Option);
        choose("EXIT", [me](Port &, int) { me->m_quitAsked = true; });
        break;
    case Page::Cross: {
        static constexpr const char *kTeams[] = {"2 VS 2", "2 VS CPU", "2 VS 1", "1 VS 2"};
        constexpr int kWays = static_cast<int>(std::size(kTeams));
        rows.push_back({"PLAYERS", kTeams[m_teams], -1, 0, [me](Port &, int by) { me->m_teams = (me->m_teams + (by < 0 ? kWays - 1 : 1)) % kWays; }});
        if (m_teams == 0) {
            choice("TEAMS", tag::kTeamOrder, {"1P+3P VS 2P+4P", "1P+2P VS 3P+4P"});
        }
        choice("HYPER GAUGE", "cross_fever_auto_gauge", {"NORMAL", "FILLS BY ITSELF"});
        choice("DUO TIME", "cross_fever_arcade_time", {"LONG", "ARCADE"});
        choose("START", [me](Port &p, int) { me->Begin(p, Mode::CrossFever, 0); });
        break;
    }
    case Page::Option: {
        difficulty("DIFFICULTY");
        rows.push_back({"TIME LIMIT", OnOff(!FeatureOn("infinite_time")), -1, 0, [](Port &, int) { SetFeature("infinite_time", !FeatureOn("infinite_time")); }});
        // (the board's: normal, turbo 1, turbo 2; or as it is set, the players choosing)
        const int speeds = game.speeds, speed = std::clamp(FeatureSetting(game.speedFeature), 0, speeds);
        if (speeds) { // (none: a game with one speed)
            rows.push_back({"GAME SPEED", speed ? "" : "PLAYER SELECT", speed ? speed : -1, speeds, [speed, speeds](Port &, int by) {
                                const int now = (speed + (by < 0 ? speeds : 1)) % (speeds + 1);
                                SetFeatureValue(TheGame().console->speedFeature, now);
                                TheGame().console->speedSetting(now);
                            }});
        }
        if (game.hiddenCharacters) {
            choice("HIDDEN CHARACTERS", "hidden_characters", {"OFF", "HOLD START", "ON THE GRID"});
        }
        screenAndButtons("PRESS A BUTTON");
        choice("AUDIO", "audio_output", {"STEREO", "MONO"});
        const int songs = static_cast<int>(TheGame().songs.size());
        if (songs) {
            char number[8];
            snprintf(number, sizeof(number), "%02d", m_song);
            rows.push_back({"SOUND TEST", number, -1, 0, [me, songs](Port &p, int by) {
                                if (by) {
                                    me->m_song = (me->m_song + by + songs) % songs;
                                } else {
                                    TheGame().console->tune(*p.machine, TheGame().songs[static_cast<size_t>(me->m_song)].number);
                                    me->m_songPlays = true;
                                }
                            }});
        }
        rows.push_back({"VIBRATION", OnOff(FeatureOn("vibration")), -1, 0, [me](Port &, int) {
                            SetFeature("vibration", !FeatureOn("vibration"));
                            me->shake[0] = me->shake[1] = FeatureOn("vibration") ? 250 : 0;
                        }});
        break;
    }
    case Page::Screen:
        rows.push_back({"FULL SCREEN", OnOff(fullScreen), -1, 0, [me](Port &, int) { me->m_fullScreenAsked = true; }});
        choice("SCREEN SHAPE", "display_shape", {"4:3", "SQUARE PIXELS", "FILL"});
        choice("SCALING", "display_scaling", {"SHARP", "WHOLE PIXELS", "SMOOTH"});
        choice("WINDOW SIZE", "window_size", {"3X", "2X", "4X", "5X", "6X"});
        choice("VSYNC", "display_vsync", {"OFF", "ON"});
        choice("WIDESCREEN", "widescreen", {"OFF", "ON"});
        choice("SOFT SHADOWS", "soft_shadows", {"OFF", "ON"});
        choice("TRANSPARENCY", "smooth_meshes", {"OFF", "ON"});
        choose("DEFAULT", [](Port &, int) {
            for (const char *name : {"display_shape", "display_scaling", "window_size", "display_vsync", "widescreen"}) {
                if (Has(name)) {
                    SetFeatureValue(name, 0);
                }
            }
            SetFeatureValue("soft_shadows", 1);
            SetFeatureValue("smooth_meshes", 1);
        });
        break;
    case Page::Buttons: {
        // (two players at a time, a column each: 3 and 4 are past them)
        const int columns = game.crossFever ? 4 : 2;
        const auto turned = [columns](int column, int by) { return (column + (by < 0 ? columns - 1 : 1)) % columns; };
        rows.push_back({"", m_padNames ? "GAMEPAD" : "KEYBOARD", -1, 0, [me](Port &, int) { me->m_padNames = !me->m_padNames; }});
        for (int n = 0; n < kButtonCount; n++) {
            rows.push_back({kButtonRows[n].label, "", -1, 0, [me, turned](Port &, int by) {
                                if (by) {
                                    me->m_column = turned(me->m_column, by);
                                } else {
                                    me->m_listening = true;
                                }
                            }});
        }
        rows.push_back({"DEFAULT", "", -1, 0, [me, turned](Port &p, int by) {
                            if (by) {
                                me->m_column = turned(me->m_column, by);
                            } else if (p.menu.controls) {
                                p.menu.controls->Reset(me->m_column);
                            }
                        }});
        break;
    }
    case Page::PauseMenu:
        if (game.speeds) {
            rows.push_back({"GAME SPEED", "", game.speed() + 1, game.speeds,
                            [&game](Port &, int by) { game.setSpeed((game.speed() + (by < 0 ? game.speeds - 1 : 1)) % game.speeds); }});
        }
        if (m_mode == Mode::Training) {
            choice("2P ACTION", "dummy_does", {"2P CONTROLS", "STAND", "CROUCH", "JUMP"});
            choice("LIFE RECOVERY", "health_refill", {"OFF", "ON"});
            if (Has("all_gems")) {
                choice("INFINITY GEMS", "all_gems", {"NORMAL", "ALL SIX"});
            }
        } else if (m_mode != Mode::Versus && (m_mode != Mode::CrossFever || m_teams == 1)) {
            difficulty("CPU DIFFICULTY");
        }
        screenAndButtons("");
        if (m_mode != Mode::Arcade && m_mode != Mode::None) {
            choose("PLAYER SELECT", [me](Port &p, int) {
                const Mode mode = me->m_mode;
                if (mode == Mode::Training || mode == Mode::Survival) {
                    me->Begin(p, mode, 0);
                } else {
                    // (the title again, unseen, and both in from there)
                    me->Leave(p);
                    me->m_mode = mode;
                }
            });
        }
        choose("EXIT GAME", [me](Port &p, int) { me->Leave(p); });
        break;
    default: break;
    }
    return rows;
}

void Console::Press(Port &port, unsigned pressed, int player) {
    const std::vector<Row> rows = Rows(port);
    const int count = static_cast<int>(rows.size());
    if (!count) {
        return;
    }
    m_row = std::clamp(m_row, 0, count - 1);
    if (m_page == Page::Buttons && (pressed & (kSticks | kButtonsAll)) && player > 0 && player != m_column) {
        m_column = player; // (each player's own)
    }
    const bool menu = m_page == Page::Main;
    if (pressed & (kUp | kDown)) {
        m_row = (m_row + (pressed & kUp ? count - 1 : 1)) % count;
        Play(port, ConsoleGame::kMove);
        return;
    }
    const Row &row = rows[static_cast<size_t>(m_row)];
    if (pressed & (kLeft | kRight)) {
        if (!row.chooses && row.change) {
            row.change(port, pressed & kLeft ? -1 : 1);
            Play(port, ConsoleGame::kMove);
        }
        return;
    }
    const bool back = (pressed & kKick2) || (!menu && (pressed & kStart));
    if (back) {
        if (m_songPlays) {
            TheGame().console->tune(*port.machine, 0);
            m_songPlays = false;
        }
        Play(port, ConsoleGame::kChoose);
        switch (m_page) {
        case Page::Main: Go(Page::None); break;
        case Page::Option:
        case Page::Cross: Go(Page::Main, MainRow(port, m_page, Mode::None)); break;
        case Page::Screen:
        case Page::Buttons: Go(m_under, m_underRow); break;
        case Page::PauseMenu: Go(pressed & kStart ? Page::None : Page::Pause); break;
        default: break;
        }
        m_settle = true;
        return;
    }
    if ((pressed & (kButtonsAll | kStart)) && row.change) {
        const bool test = row.label == "SOUND TEST";
        if (!test) {
            Play(port, row.mode != Mode::None || row.label == "START" ? ConsoleGame::kStartSound : ConsoleGame::kChoose);
        }
        m_askPlayer = player;
        row.change(port, row.chooses || test || m_page == Page::Buttons ? 0 : 1);
        if (m_page == Page::Buttons && m_row == 0) {
            return;
        }
        m_settle = true;
    }
}

bool Console::Stopped(Port &port) {
    if (!On(port)) {
        if (TheGame().console) {
            TheGame().console->coinsNeeded = false;
        }
        Go(Page::None);
        m_mode = Mode::None;
        m_ask = Ask::None;
        m_listening = false;
        return false;
    }
    const bool paused = m_page == Page::Pause || m_page == Page::PauseMenu ||
                        ((m_page == Page::Screen || m_page == Page::Buttons) && m_under == Page::PauseMenu);
    if (!paused) {
        return false;
    }
    if (!TheGame().console->fighting()) {
        Go(Page::None); // (a state loaded, the board reset from the in-game menu)
        return false;
    }
    int player = 0;
    if (const unsigned pressed = m_listening ? 0 : Edges(port.pad, player)) {
        if (m_page != Page::Pause) {
            Press(port, pressed, player);
        } else if (pressed & kStart) {
            Go(Page::None);
            m_settle = true;
        } else if (pressed & kButtonsAll) {
            Play(port, ConsoleGame::kChoose);
            Go(Page::PauseMenu);
            m_settle = true;
        }
    }
    if (FastForward()) {
        return false; // (left for the title)
    }
    TheGame().console->soundWhileStopped(*port.machine);
    port.machine->RunSoundAlone();
    return true;
}

void Console::Frame(Port &port, uint16_t *pads) {
    if (!On(port)) {
        return;
    }
    ConsoleGame &game = *TheGame().console;
    game.graphics = &port.roms.graphics;
    const bool playing = game.playing();
    // Another mode than this menu's own (chosen in the in-game menu), or a session's start: the game is let be
    const bool other = (m_mode == Mode::Training || m_mode == Mode::Colours || m_mode == Mode::Survival) ||
                       (FastForward() && m_ask != Ask::ToTitle) || port.TakenElsewhere();
    game.coinsNeeded = !playing && !other;
    game.menuShown = m_page != Page::None;
    game.panelShown = false;
    game.linesDrawn = m_mode == Mode::Survival || m_mode == Mode::CrossFever;
    uint16_t given[Machine::kMaxPlayers] = {};
    const auto nobody = [pads] { std::fill_n(pads, +Machine::kMaxPlayers, static_cast<uint16_t>(0)); };

    if (m_ask == Ask::ToTitle) {
        // (a coin as soon as the board takes one, then the menu over the title)
        m_askFrames++;
        nobody();
        if (game.coinTitle()) {
            SetFastForward(false);
            m_ask = Ask::None;
            m_settle = true;
            if (m_mode == Mode::Versus || m_mode == Mode::CrossFever) {
                Begin(port, m_mode, 0);
            } else {
                Go(Page::Main, m_underRow);
            }
        } else if (m_askFrames > 6000) {
            SetFastForward(false);
            m_ask = Ask::None;
        } else if (game.booted() && m_askFrames % 32 < 6) {
            pads[0] = kCoin;
        }
        return;
    }
    if (m_mode == Mode::Arcade || m_mode == Mode::Versus || m_mode == Mode::CrossFever) {
        if (!playing && m_ask != Ask::Start) {
            if (++m_gone > 30) { // (the game is over: the show again)
                m_mode = Mode::None;
                Teams(false);
                game.credits(0);
            }
        } else {
            m_gone = 0;
        }
    } else if ((m_mode == Mode::Training || m_mode == Mode::Colours || m_mode == Mode::Survival) && !playing && !FastForward()) {
        if (++m_gone > 600) {
            m_mode = Mode::None;
        }
    } else if (playing) {
        m_gone = 0;
    }
    if (m_ask == Ask::Start) {
        // (Start as the board would have it: pressed, let go, and again until the player is in; then the other's, for a match
        // of two)
        m_askFrames++;
        const int in = game.playersIn();
        const bool cross = m_mode == Mode::CrossFever, two = m_mode == Mode::Versus || (cross && m_teams != 1);
        const int want = two ? 3 : 1 << m_askPlayer;
        if (playing && (in & want) == want) {
            m_ask = Ask::None;
            game.credits(0);
        } else {
            const int next = playing && two ? ((in & 1) ? 1 : 0) : m_askPlayer; // (a side)
            if (m_askFrames % 40 < 6 && m_askFrames > 2) {
                given[cross ? std::max(tag::Person(next, 0), 0) : next] = kStart;
            }
        }
        std::copy_n(given, +Machine::kMaxPlayers, pads);
        return;
    }
    if (m_mode == Mode::Versus && game.versusOver()) {
        // (on the board the winner would go on with its team: here both choose again)
        Leave(port);
        m_mode = Mode::Versus;
        nobody();
        return;
    }
    if (m_mode == Mode::Survival && SurvivalOver() >= 0) {
        // (the count is shown for a while, or until a button: then the menu)
        const int since = SurvivalOver();
        uint16_t any = 0;
        for (int n = 0; n < Machine::kMaxPlayers; n++) {
            any |= pads[n];
        }
        if (since > 460 || (since > kCounted + 20 && (any & (kButtonsAll | kStart)))) {
            Leave(port);
        }
        nobody();
        return;
    }

    if (!playing && !other) {
        // The front of the game
        if (m_coin > 0) {
            m_coin--;
            nobody();
            pads[0] = kCoin;
            return;
        }
        if (m_listening) {
            nobody();
            return;
        }
        int player = 0;
        const unsigned pressed = Edges(pads, player);
        const bool title = game.coinTitle();
        if (!title) {
            Go(Page::None);
            if ((pressed & kStart) && game.booted()) {
                m_coin = 6;
            }
        } else if (m_page == Page::None) {
            if (pressed & kStart) {
                m_askPlayer = player;
                Play(port, ConsoleGame::kChoose);
                Go(Page::Main);
            }
        } else if (pressed) {
            Press(port, pressed, player);
        }
        // (a coin of the player's own is the board's; nothing else reaches it)
        for (int n = 0; n < Machine::kMaxPlayers; n++) {
            pads[n] &= kCoin;
        }
        return;
    }

    // A game being played: Start stops it (with light punch held it is the board's: the taunt)
    uint16_t held[Machine::kMaxPlayers];
    std::copy_n(pads, +Machine::kMaxPlayers, held);
    int player = 0;
    const unsigned pressed = Edges(held, player);
    if (m_mode != Mode::Colours && !FastForward() && game.fighting()) {
        const bool cross = m_mode == Mode::CrossFever;
        for (int n = 0; n < (cross ? +Machine::kMaxPlayers : 2); n++) {
            // (the side a person is on, in a match of teams)
            const int side = !cross ? n : tag::Person(0, 0) == n || tag::Person(0, 1) == n ? 0 : tag::Person(1, 0) == n || tag::Person(1, 1) == n ? 1 : -1;
            const bool in = side >= 0 && ((game.playersIn() >> side) & 1);
            if (in && (held[n] & kStart) && !(held[n] & kPunch1)) {
                pads[n] &= static_cast<uint16_t>(~kStart);
                if (pressed & kStart) {
                    m_pausedBy = m_mode == Mode::Training ? 0 : n;
                    Go(Page::Pause);
                    m_settle = true;
                }
            }
            if (n >= 2) {
                continue;
            }
            const int health = game.health(n), whose = cross ? tag::OnPoint(n) : n;
            if (FeatureOn("vibration") && whose >= 0 && (cross || in) && m_health[n] >= 0 && health < m_health[n] && health / 0x1000 == m_health[n] / 0x1000) {
                shake[whose] = 120 + std::min(m_health[n] - health, 40) * 8;
            }
            m_health[n] = health;
        }
    } else {
        m_health[0] = m_health[1] = -1;
        if (m_mode == Mode::Colours && playing && !FastForward() && (pressed & kStart)) {
            Leave(port); // (the colour editor: Start goes back to the menu)
            nobody();
        }
    }
}

bool Console::Listen(Port &port, const SDL_Event &event) {
    if (!m_listening) {
        return false;
    }
    const int action = port.menu.controls && m_row >= 1 && m_row <= kButtonCount ? ActionOf(*port.menu.controls, m_row - 1) : -1;
    if (action < 0) {
        m_listening = false;
        return false;
    }
    bool taken = false;
    std::string said;
    const Controls::Heard heard = port.menu.controls->Listen(event, m_column, action, taken, said);
    if (heard == Controls::Heard::Bound || heard == Controls::Heard::Cleared) {
        m_padNames = event.type != SDL_EVENT_KEY_DOWN;
    }
    if (heard != Controls::Heard::Nothing && heard != Controls::Heard::Refused) {
        m_listening = false;
        m_settle = true;
    }
    return taken;
}

void Console::Sound(std::vector<int16_t> &sound) const {
    if (!TheGame().console || FeatureValue("audio_output") != 1) {
        return;
    }
    for (size_t n = 0; n + 1 < sound.size(); n += 2) {
        sound[n] = sound[n + 1] = static_cast<int16_t>((sound[n] + sound[n + 1]) / 2);
    }
}

const char *Console::Title() const {
    switch (m_page) {
    case Page::Cross: return "CROSS FEVER";
    case Page::Option: return "OPTION";
    case Page::Screen: return "SCREEN SETUP";
    case Page::Buttons: return "BUTTON CONFIG.";
    case Page::PauseMenu: return "PAUSE MENU";
    default: return "";
    }
}

// The lines the game's sources show over the picture (a survival's count, who is on point in a team), in the game's letters
void Console::Lines(const Port &port, uint32_t *pixels, int width, int height) const {
    const std::vector<uint8_t> &letters = port.roms.graphics;
    const Canvas canvas{pixels, width, height, 0};
    if (SurvivalOver() >= 0) {
        if (SurvivalOver() < kCounted) {
            return;
        }
        // (black before the game goes on to a round nobody plays)
        canvas.Dim(std::clamp(35 - (SurvivalOver() - kCounted - 40), 0, 35));
    }
    for (const HudLine &line : Hud()) {
        // (who is on point, "P1": as the game writes it)
        const std::string text = line.pointMarker && line.text.size() == 2 ? std::string{line.text[1], 'P'} : Upper(line.text);
        const bool title = text == "SURVIVAL OVER";
        const int wide = Width(title ? 1 : 0, text), at = static_cast<int>(line.x * static_cast<float>(width));
        const int x = line.align < 0 ? at : line.align > 0 ? at - wide : at - wide / 2;
        Text(canvas, letters, std::clamp(x, 0, std::max(width - wide, 0)), static_cast<int>(line.y * static_cast<float>(height)), title ? 1 : 0, text,
             title ? kGold : kText);
    }
}

void Console::Draw(const Port &port, uint32_t *pixels, int width, int height) const {
    if (m_ask == Ask::ToTitle && On(port)) {
        std::fill_n(pixels, static_cast<size_t>(width) * height, 0xFF000000u); // (the board starting again is not seen)
        return;
    }
    if (On(port) && TheGame().console->linesDrawn && !port.menu.IsOpen() && !FastForward() && (m_page == Page::None || m_page == Page::Pause)) {
        Lines(port, pixels, width, height);
    }
    const bool editing = m_mode == Mode::Colours && colours::EditorAnimation();
    if ((editing || m_mode == Mode::Training || m_mode == Mode::Survival) && On(port) && !port.menu.IsOpen()) {
        // (nor is the way to the training round or to the colour editor: black, or the editor as it last was)
        const size_t size = static_cast<size_t>(width) * height;
        if (editing && TheGame().console->panelShown) {
            m_kept.assign(pixels, pixels + size);
        } else if (editing && m_kept.size() == size) {
            std::copy(m_kept.begin(), m_kept.end(), pixels);
        } else if (editing || FastForward()) {
            std::fill_n(pixels, size, 0xFF000000u);
        }
    }
    if (m_page == Page::None || !On(port) || port.menu.IsOpen() || width < Video::kWidth) {
        return;
    }
    const std::vector<uint8_t> &letters = port.roms.graphics;
    const Canvas canvas{pixels, width, height, (width - Video::kWidth) / 2};
    const bool paused = m_page == Page::Pause || m_page == Page::PauseMenu || m_under == Page::PauseMenu;
    canvas.Dim(m_page == Page::Main || !paused ? 30 : 45);
    if (m_page == Page::Pause) {
        Middle(canvas, letters, HasOutlined() ? 92 : 100, HasOutlined() ? 2 : 1, std::to_string(m_pausedBy + 1) + "P PAUSE", kGold);
        return;
    }
    const std::vector<Row> rows = Rows(port);
    const int count = static_cast<int>(rows.size()), chosen = std::clamp(m_row, 0, std::max(count - 1, 0));
    if (m_page == Page::Main) {
        const int tall = std::min(39, count > 1 ? 188 / (count - 1) : 39); // (the outlined letters, 32 high, as many rows as there are)
        for (int n = 0; n < count; n++) {
            const std::string &label = rows[static_cast<size_t>(n)].label;
            if (HasOutlined()) {
                Middle(canvas, letters, (224 - 32 - (count - 1) * tall) / 2 + n * tall, 2, label, n == chosen ? kGold : kBlue);
            } else {
                const int step = count > 5 ? 26 : 28;
                Middle(canvas, letters, (count > 5 ? (224 - 16 - (count - 1) * step) / 2 : 46) + n * step, 1, label, n == chosen ? kChosen : kBlue);
            }
        }
        return;
    }
    Middle(canvas, letters, 14, 1, Title(), kGold);
    Middle(canvas, letters, 208, 0, m_page == Page::PauseMenu ? "PRESS START BUTTON TO CONTINUE" : "PRESS START BUTTON TO EXIT", kText);
    if (m_page == Page::Buttons) {
        const Controls *controls = port.menu.controls;
        const auto value = [&](int column, int row) -> std::string {
            const int action = controls ? ActionOf(*controls, row) : -1;
            if (action < 0) {
                return "---";
            }
            const std::string text = m_padNames ? ShortPad(controls->Pad(column, action)) : Upper(Controls::KeyLabel(controls->Key(column, action)));
            return text == "NO KEY" ? "---" : text;
        };
        const auto across = [&](int column, int y, const std::string &text, int ink) {
            const std::string cut = text.substr(0, 13);
            Text(canvas, letters, (column ? 312 : 72) - Width(0, cut) / 2, y, 0, cut, ink);
        };
        const int first = m_column / 2 * 2; // (the two players shown)
        across(0, 42, std::to_string(first + 1) + "PLAYER", kText);
        across(1, 42, std::to_string(first + 2) + "PLAYER", kText);
        for (int n = 0; n < count; n++) {
            const int y = 42 + n * 14 + (n ? 4 : 0);
            const bool here = n == chosen;
            if (n == 0) {
                Middle(canvas, letters, y, 0, "< " + rows[0].value + " >", here ? kChosen : kBlue);
                continue;
            }
            const bool isDefault = n == count - 1;
            if (!isDefault) {
                Middle(canvas, letters, y, 0, rows[static_cast<size_t>(n)].label, kText);
            }
            for (int column = 0; column < 2; column++) {
                const bool on = here && first + column == m_column;
                const bool waits = on && m_listening;
                if (waits && (port.tick / 16) % 2) {
                    continue;
                }
                across(column, y, isDefault ? "DEFAULT" : waits ? "PRESS BUTTON" : value(first + column, n - 1), on ? kChosen : kBlue);
            }
        }
        return;
    }
    const int step = m_page == Page::PauseMenu ? (count > 7 ? 19 : 22) : 18, top = 50;
    for (int n = 0; n < count; n++) {
        const Row &row = rows[static_cast<size_t>(n)];
        const int y = top + n * step, ink = n == chosen ? kChosen : kBlue;
        if (row.value.empty() && row.stars < 0) {
            Middle(canvas, letters, y, 0, row.label, ink);
            continue;
        }
        Text(canvas, letters, 176 - Width(0, row.label), y, 0, row.label, ink);
        if (row.stars >= 0) {
            for (int star = 0; star < row.of; star++) {
                Star(canvas, 200 + star * 10, y, star < row.stars ? kYellow : kGrey);
            }
        } else {
            Text(canvas, letters, 200, y, 0, row.value, ink);
        }
    }
}

} // namespace port
