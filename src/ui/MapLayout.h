// File:    src/ui/MapLayout.h
// Owner:   Rabia (GUI)
// Purpose: The scenario files have no coordinates, so the GUI places every
//          location itself, ONCE, when a file is loaded. Same file -> same map.
//
// Method (force-directed, Fruchterman-Reingold style):
//   1. start on a grid in location order (no random numbers);
//   2. repeat a FIXED number of times: every pair of nearby locations pushes
//      apart (k*k/d), every road pulls its two ends together (d*d/k), and each
//      move is capped by a "temperature" that shrinks to 0;
//   3. scale so an average road is about 120 units long.
// Blocked roads count too, so closing a road never moves the map.
// Cost: O(V*V) per step for the pushes, plus O(E) for the pulls.
#ifndef RESQGRID_MAP_LAYOUT_H
#define RESQGRID_MAP_LAYOUT_H

#include <SFML/Graphics.hpp>
#include "../core/Environment.h"
#include "../containers/DynamicArray.h"

class MapLayout {
public:
    DynamicArray<sf::Vector2f> pos;     // pos[loc], world units
    DynamicArray<int> lane;             // lane[c]: 0, or +1/-1... for parallel roads
    sf::Vector2f minPos;
    sf::Vector2f maxPos;
    int minCost = 1;
    int maxCost = 1;

    void compute(const Environment& env);

    // sideways shift that keeps parallel roads apart (same for both directions)
    sf::Vector2f laneShift(const Environment& env, int c) const;

private:
    DynamicArray<double> x, y, dx, dy;

    void startOnGrid(int n);
    void forceStep(const Environment& env, double k, double temp);
    void scaleToWorld(const Environment& env, double k);
    void findLanes(const Environment& env);
};

#endif // RESQGRID_MAP_LAYOUT_H
