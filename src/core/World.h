// File:    src/core/World.h
// Owner:   Shared (agreed on day 1, committed by Rabia)
// Purpose: All the data of one run. The loader fills it and every module
//          reads and changes the same copy. Inside the program everything is
//          an index (0..n-1); file IDs are only used for reading and the log.
#ifndef RESQGRID_WORLD_H
#define RESQGRID_WORLD_H

#include "Types.h"
#include "Environment.h"
#include "Robot.h"
#include "Request.h"
#include "../containers/DynamicArray.h"
#include "../containers/HashMap.h"

// PARAM lines. The last two are our own, with defaults.
struct Params {
    int maxSteps = 0;
    int speed = 1;                    // cost units per step
    int batteryPerCostUnit = 1;
    int batteryPerWorkStep = 1;
    int rechargePerStep = 1;
    int agingInterval = 50;           // A in the priority key
    int lowBatteryPercent = 30;
};

// One EVENTS record.
struct Event {
    int       time = 0;
    EventType type = EventType::BLOCK;
    int       refId = 0;              // ID from the file
    int       refIndex = NO_INDEX;    // the same thing as an index
    int       value = 0;              // new urgency for SET_URGENCY
    int       line = 0;               // line in the file, for messages
};

struct World {
    Str    scenarioName;
    Params params;

    Environment env;                  // locations, roads, chargers, networkVersion

    DynamicArray<Robot>   robots;     // file order
    DynamicArray<int>     robotsById; // robot indices sorted by robot ID
    DynamicArray<Request> requests;   // sorted by report time
    DynamicArray<Event>   events;     // sorted by time

    // ID -> index maps
    HashMap<int> locIndex;
    HashMap<int> connIndex;
    HashMap<int> robotIndex;
    HashMap<int> requestIndex;

    int currentTime = 0;
    int nextRequest = 0;              // first request not reported yet
    int nextEvent = 0;                // first event not applied yet
    bool networkChangedThisStep = false;

    int networkVersion() const { return env.networkVersion; }
};

#endif // RESQGRID_WORLD_H
