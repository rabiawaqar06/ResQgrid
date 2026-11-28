// File:    src/ui/Theme.h
// Owner:   Rabia (GUI)
// Purpose: One palette and one set of sizes for the whole GUI, matching the
//          pixel-art sprites, plus small colour helpers.
#ifndef RESQGRID_THEME_H
#define RESQGRID_THEME_H

#include <SFML/Graphics.hpp>
#include "../core/Types.h"

// --- colours ---
const sf::Color BG_COLOR(26, 29, 42);
const sf::Color GROUND_A(40, 52, 50);
const sf::Color GROUND_B(44, 57, 54);
const sf::Color GROUND_EDGE(62, 82, 70);
const sf::Color PANEL_COLOR(22, 24, 36);
const sf::Color PANEL_EDGE(64, 68, 96);
const sf::Color BUTTON_COLOR(42, 46, 66);
const sf::Color BUTTON_HOVER(60, 66, 94);
const sf::Color TEXT_COLOR(246, 238, 216);
const sf::Color DIM_TEXT(150, 156, 180);
const sf::Color ACCENT(255, 216, 92);
const sf::Color ROAD_LIGHT(214, 204, 176);
const sf::Color ROAD_DARK(126, 118, 102);
const sf::Color BLOCKED_COLOR(232, 76, 76);
const sf::Color GOOD_COLOR(118, 206, 112);
const sf::Color BAD_COLOR(232, 76, 76);
const sf::Color REROUTE_COLOR(206, 120, 255);
const sf::Color OFFLINE_TINT(120, 120, 132);

// --- sizes (world units on the map, pixels in the UI) ---
const float NODE_SIZE = 34.f;
const float JUNCTION_SIZE = 16.f;
const float ROBOT_SIZE = 30.f;
const float REQUEST_SIZE = 22.f;
const float ROAD_WIDTH = 7.f;
const float BAR_HEIGHT = 56.f;
const float PANEL_WIDTH = 400.f;

inline sf::Color withAlpha(sf::Color c, float a) {
    if (a < 0.f) {
        a = 0.f;
    }
    if (a > 1.f) {
        a = 1.f;
    }
    c.a = (std::uint8_t)(c.a * a);
    return c;
}

inline sf::Color mix(sf::Color a, sf::Color b, float f) {
    return sf::Color((std::uint8_t)(a.r + (b.r - a.r) * f), (std::uint8_t)(a.g + (b.g - a.g) * f),
                     (std::uint8_t)(a.b + (b.b - a.b) * f));
}

inline sf::Color locationColor(LocationType t) {
    if (t == LocationType::BUILDING) return sf::Color(96, 156, 236);
    if (t == LocationType::HOSPITAL) return sf::Color(246, 244, 236);
    if (t == LocationType::DEPOT) return sf::Color(170, 118, 74);
    if (t == LocationType::CHARGING) return sf::Color(118, 206, 112);
    if (t == LocationType::COMMAND) return sf::Color(232, 76, 76);
    return sf::Color(144, 146, 156);
}

inline sf::Color capabilityColor(Capability c) {
    if (c == Capability::MEDICAL) return sf::Color(255, 140, 180);
    if (c == Capability::FIRE) return sf::Color(232, 76, 76);
    if (c == Capability::SUPPLY) return sf::Color(246, 160, 64);
    if (c == Capability::SEARCH) return sf::Color(96, 170, 246);
    return sf::Color(118, 206, 112);
}

inline sf::Color urgencyColor(int urgency) {
    if (urgency <= 1) return sf::Color(118, 206, 112);
    if (urgency == 2) return sf::Color(190, 222, 90);
    if (urgency == 3) return sf::Color(255, 216, 92);
    if (urgency == 4) return sf::Color(246, 148, 64);
    return sf::Color(232, 76, 76);
}

inline sf::Color stateColor(RobotState s) {
    if (s == RobotState::AVAILABLE) return sf::Color(118, 206, 112);
    if (s == RobotState::TRAVELLING) return sf::Color(124, 236, 244);
    if (s == RobotState::PERFORMING) return sf::Color(246, 148, 64);
    if (s == RobotState::RETURNING) return sf::Color(176, 132, 232);
    if (s == RobotState::RECHARGING) return sf::Color(255, 238, 120);
    return OFFLINE_TINT;
}

inline Str stateLetter(RobotState s) {
    if (s == RobotState::AVAILABLE) return "A";
    if (s == RobotState::TRAVELLING) return "T";
    if (s == RobotState::PERFORMING) return "W";
    if (s == RobotState::RETURNING) return "R";
    if (s == RobotState::RECHARGING) return "C";
    return "X";
}

// colour of a log line, from its kind word ("t=4 REROUTE ...")
inline sf::Color logColor(const Str& line) {
    if (line.find(" REROUTE ") != Str::npos) return REROUTE_COLOR;
    if (line.find(" EVENT ") != Str::npos) return sf::Color(246, 148, 64);
    if (line.find(" COMPLETE ") != Str::npos) return GOOD_COLOR;
    if (line.find(" FAIL ") != Str::npos || line.find(" INVALID ") != Str::npos) return BAD_COLOR;
    if (line.find(" ASSIGN ") != Str::npos) return sf::Color(124, 236, 244);
    if (line.find(" REJECT ") != Str::npos) return ACCENT;
    if (line.find(" RELEASE ") != Str::npos) return sf::Color(255, 140, 180);
    if (line.find(" WARN ") != Str::npos) return sf::Color(236, 160, 44);
    if (line.find(" STATS ") != Str::npos) return ACCENT;
    if (line.find(" REQUEST ") != Str::npos) return TEXT_COLOR;
    if (line.find(" ARRIVE ") != Str::npos) return sf::Color(150, 190, 240);
    return DIM_TEXT;
}

#endif // RESQGRID_THEME_H
