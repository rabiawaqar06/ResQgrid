// File:    src/ui/MapView.h
// Owner:   Rabia (GUI)
// Purpose: Draws the map from the World: ground, roads, locations, requests,
//          robots and effects, and finds what is under the mouse.
//
// A robot is drawn where the World says it is: at pos[location], or on road
// onConn, `progress` units away from `location`. Smooth movement only blends
// the position before the step into the position after it along the robot's
// real road (one road, or two roads through the node it just reached);
// anything longer simply jumps, so nothing is guessed.
#ifndef RESQGRID_MAP_VIEW_H
#define RESQGRID_MAP_VIEW_H

#include <SFML/Graphics.hpp>
#include "Session.h"
#include "Assets.h"
#include "Camera.h"
#include "Effects.h"

const int SEL_NONE = 0;
const int SEL_ROBOT = 1;
const int SEL_REQUEST = 2;
const int SEL_LOCATION = 3;

struct Selection {
    int kind = SEL_NONE;
    int index = NO_INDEX;
};

class MapView {
public:
    // world part (the window must be using cam.view)
    void draw(sf::RenderWindow& window, const Session& s, const Assets& assets, const Camera& cam,
              const Effects& fx, Selection sel, Selection hover, float anim, float clock);
    // labels and badges in screen pixels (the window must be using the UI view)
    void drawLabels(sf::RenderWindow& window, const Session& s, const Assets& assets, const Camera& cam);

    Selection pick(const Session& s, sf::Vector2f point) const;
    sf::Vector2f robotPos(const Session& s, int ri) const;

private:
    // per-frame values, set at the start of draw()
    float ppu = 1.f;              // screen pixels per world unit
    bool detailed = true;         // icons big enough to show sprites
    float anim = 1.f;             // 0 = position before the step, 1 = after
    float clock = 0.f;            // seconds since start (pulses)
    sf::FloatRect seen;           // visible part of the world

    DynamicArray<sf::Vector2f> reqPos;
    DynamicArray<int> reqShown;       // 1 if the request marker is drawn
    DynamicArray<int> curSlot, prevSlot, curCount, prevCount;

    void placeRobots(const Session& s);
    void placeRequests(const Session& s, const Effects& fx);
    sf::Vector2f movingPos(const Session& s, int ri) const;
    bool onScreen(sf::Vector2f p, float margin) const;

    void drawGround(sf::RenderWindow& window, const Session& s);
    void drawRoads(sf::RenderWindow& window, const Session& s, const Effects& fx);
    void drawRouteEffects(sf::RenderWindow& window, const Session& s, const Effects& fx);
    void drawPlannedRoute(sf::RenderWindow& window, const Session& s, int ri);
    void drawLocations(sf::RenderWindow& window, const Session& s, const Assets& assets, const Effects& fx,
                       Selection sel, Selection hover);
    void drawRequests(sf::RenderWindow& window, const Session& s, const Assets& assets, const Effects& fx,
                      Selection sel, Selection hover);
    void drawRobots(sf::RenderWindow& window, const Session& s, const Assets& assets, const Effects& fx,
                    Selection sel, Selection hover);
};

#endif // RESQGRID_MAP_VIEW_H
