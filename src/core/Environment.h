// File:    src/core/Environment.h
// Owner:   Rabia
// Purpose: The map: locations, roads, adjacency lists, chargers and the
//          network version. Each road is ONE Connection record and both of its
//          ends point to it, so blocking it closes both directions at once.
#ifndef RESQGRID_ENVIRONMENT_H
#define RESQGRID_ENVIRONMENT_H

#include "Types.h"
#include "../containers/DynamicArray.h"
#include "../containers/LinkedList.h"

struct Location {
    int          id = 0;
    Str          name;
    LocationType type = LocationType::JUNCTION;
    bool         stationOpen = true;    // only used for CHARGING
};

struct Connection {
    int        id = 0;
    int        a = NO_INDEX;            // location index of one end
    int        b = NO_INDEX;            // location index of the other end
    int        cost = 0;
    ConnStatus status = ConnStatus::OPEN;

    // the end that is not loc
    int other(int loc) const { return loc == a ? b : a; }
};

// One entry in a location's adjacency list.
struct AdjEntry {
    int neighbour = NO_INDEX;   // location at the other end
    int conn = NO_INDEX;        // index into connections
};

class Environment {
public:
    DynamicArray<Location>             locations;
    DynamicArray<Connection>           connections;
    DynamicArray<LinkedList<AdjEntry>> adjacency;   // adjacency[loc]
    DynamicArray<int>                  chargers;    // indices of CHARGING locations
    int networkVersion = 0;                         // +1 on every real UNBLOCK

    int addLocation(const Location& place);         // returns its index
    int addConnection(const Connection& road);      // a, b are indices; returns its index

    bool block(int c);                              // false if already blocked
    bool unblock(int c);                            // false if already open
    bool isOpen(int c) const;

    bool setStationOpen(int loc, bool open);        // false if not a charger or no change
    bool isOpenCharger(int loc) const;

    void clear();

    int locationCount() const   { return locations.size(); }
    int connectionCount() const { return connections.size(); }
    const LinkedList<AdjEntry>& neighbours(int loc) const { return adjacency[loc]; }
};

#endif // RESQGRID_ENVIRONMENT_H
