// File:    src/ui/ControlBar.h
// Owner:   Rabia (GUI)
// Purpose: The bar at the top: Open, Reset, Play/Pause, Step, speed 1/2/5/10,
//          End, and the current time step.
#ifndef RESQGRID_CONTROL_BAR_H
#define RESQGRID_CONTROL_BAR_H

#include <SFML/Graphics.hpp>
#include "Assets.h"
#include "Session.h"

const int BTN_NONE = -1;
const int BTN_OPEN = 0;
const int BTN_RESET = 1;
const int BTN_PLAY = 2;
const int BTN_STEP = 3;
const int BTN_SPEED = 4;          // BTN_SPEED + 0..3
const int BTN_END = 8;
const int BTN_COUNT = 9;

const int SPEED_COUNT = 4;
const int SPEEDS[SPEED_COUNT] = { 1, 2, 5, 10 };   // steps per second

class ControlBar {
public:
    void layout();
    int buttonAt(sf::Vector2f mouse) const;
    void draw(sf::RenderWindow& window, const Assets& assets, const Session& s, bool playing,
              int speedIndex, sf::Vector2f mouse, float fps);

private:
    sf::FloatRect box[BTN_COUNT];
};

#endif // RESQGRID_CONTROL_BAR_H
