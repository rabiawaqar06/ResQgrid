// File:    src/core/Environment.cpp
// Owner:   Rabia
// Purpose: Building the map and changing road and station status.
#include "Environment.h"

int Environment::addLocation(const Location& place) {
    locations.push_back(place);
    adjacency.push_back(LinkedList<AdjEntry>());
    int loc = locations.size() - 1;
    if (place.type == LocationType::CHARGING) {
        chargers.push_back(loc);
    }
    return loc;
}

int Environment::addConnection(const Connection& road) {
    connections.push_back(road);
    int c = connections.size() - 1;

    // same road record at both ends
    AdjEntry entry;
    entry.conn = c;
    entry.neighbour = road.b;
    adjacency[road.a].pushBack(entry);
    entry.neighbour = road.a;
    adjacency[road.b].pushBack(entry);
    return c;
}

bool Environment::block(int c) {
    if (connections[c].status == ConnStatus::BLOCKED) {
        return false;
    }
    connections[c].status = ConnStatus::BLOCKED;
    return true;
}

bool Environment::unblock(int c) {
    if (connections[c].status == ConnStatus::OPEN) {
        return false;
    }
    connections[c].status = ConnStatus::OPEN;
    networkVersion++;
    return true;
}

bool Environment::isOpen(int c) const {
    return connections[c].status == ConnStatus::OPEN;
}

bool Environment::setStationOpen(int loc, bool open) {
    if (locations[loc].type != LocationType::CHARGING || locations[loc].stationOpen == open) {
        return false;
    }
    locations[loc].stationOpen = open;
    return true;
}

bool Environment::isOpenCharger(int loc) const {
    return locations[loc].type == LocationType::CHARGING && locations[loc].stationOpen;
}

void Environment::clear() {
    locations.clear();
    connections.clear();
    adjacency.clear();
    chargers.clear();
    networkVersion = 0;
}
