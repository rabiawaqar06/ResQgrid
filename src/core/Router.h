// File:    src/core/Router.h
// Owner:   Rabia
// Purpose: Dijkstra with lazy deletion over OPEN roads, routes read back from
//          the pred arrays, and the nearest open charger.
//
// Roads are undirected, so one run FROM THE REQUEST gives the distance to every
// robot; then routeFrom(robot loc) gives the route robot -> request. After a
// run from the robot itself, use routeTo(target). A route is a queue of
// connection indices; an empty route (already there) is valid.
#ifndef RESQGRID_ROUTER_H
#define RESQGRID_ROUTER_H

#include "Types.h"
#include "Environment.h"
#include "../containers/DynamicArray.h"
#include "../containers/MinHeap.h"
#include "../containers/Queue.h"

// One heap entry, smaller distance first.
struct DistEntry {
    int dist = 0;
    int node = NO_INDEX;
    bool operator<(const DistEntry& other) const { return dist < other.dist; }
};

class Router {
public:
    explicit Router(const Environment& env);

    void run(int s);                                    // Dijkstra from location s
    int source() const { return src; }

    int distanceTo(int loc) const;                      // INF_DIST if unreachable or no run yet
    bool reachable(int loc) const;

    bool routeFrom(int start, Queue<int>& out) const;   // start -> source
    bool routeTo(int target, Queue<int>& out) const;    // source -> target

    int nearestOpenCharger() const;                     // NO_INDEX if none; tie -> smaller ID
    Str routeToString(int start, const Queue<int>& route) const;   // e.g. "2-4-7-5"

    int runs() const { return runCount; }

private:
    const Environment& env;
    DynamicArray<int>  dist;
    DynamicArray<int>  predLoc;     // previous location on the best path
    DynamicArray<int>  predConn;    // road used to get here
    MinHeap<DistEntry> heap;
    int src = NO_INDEX;
    int runCount = 0;
};

#endif // RESQGRID_ROUTER_H
