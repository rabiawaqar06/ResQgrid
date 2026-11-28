// File:    src/ui/Effects.h
// Owner:   Rabia (GUI)
// Purpose: Short-lived highlights (a road flashing, a new route glowing, a
//          marker growing...). They are made ONLY from the real log lines the
//          simulation wrote in the step that just ran, so nothing is invented.
#ifndef RESQGRID_EFFECTS_H
#define RESQGRID_EFFECTS_H

#include <SFML/Graphics.hpp>
#include "../core/World.h"
#include "../containers/DynamicArray.h"

const int FX_ROAD_BLOCK = 0;      // index = connection
const int FX_ROAD_OPEN = 1;       // index = connection
const int FX_STATION_DOWN = 2;    // index = location
const int FX_STATION_UP = 3;      // index = location
const int FX_URGENCY = 4;         // index = request
const int FX_ROBOT_OFF = 5;       // index = robot
const int FX_ROBOT_ON = 6;        // index = robot
const int FX_REROUTE = 7;         // index = robot, path = new route
const int FX_ASSIGN = 8;          // index = robot, path = route
const int FX_COMPLETE = 9;        // index = request
const int FX_FAIL = 10;           // index = request

struct Effect {
    int kind = 0;
    int index = NO_INDEX;
    float age = 0.f;
    float life = 1.f;
    DynamicArray<int> path;       // location indices, for REROUTE / ASSIGN
};

// a message banner at the top of the map
struct Toast {
    Str text;
    sf::Color color;
    float age = 0.f;
};

class Effects {
public:
    DynamicArray<Effect> list;
    DynamicArray<Toast> toasts;

    void clear();
    void addFromLine(const Str& line, const World& world);
    void update(float dt);

    // 1 just started ... 0 finished (or none): the newest matching effect
    float strength(int kind, int index) const;

private:
    void add(int kind, int index, float life);
    void addToast(const Str& text, sf::Color color);
};

#endif // RESQGRID_EFFECTS_H
