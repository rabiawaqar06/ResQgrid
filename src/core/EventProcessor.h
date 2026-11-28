// File:    src/core/EventProcessor.h
// Owner:   Rabia
// Purpose: Phase 1 of every step: apply the events of this step, in file
//          order. A redundant event is only a warning. Rerouting is NOT done
//          here; this class only sets world.networkChangedThisStep.
#ifndef RESQGRID_EVENT_PROCESSOR_H
#define RESQGRID_EVENT_PROCESSOR_H

#include "World.h"
#include "../containers/IndexedMaxHeap.h"
#include "../output/Logger.h"

class EventProcessor {
public:
    EventProcessor(World& world, IndexedMaxHeap& pending, Logger& log);

    // apply every event with time <= t; returns true if a road or station changed
    bool applyEventsAt(int t);

    int reassignmentCount() const { return reassignments; }   // requests released by ROBOT_OFFLINE

private:
    void applyBlock(const Event& e);
    void applyUnblock(const Event& e);
    void applyStationDown(const Event& e);
    void applyStationUp(const Event& e);
    void applySetUrgency(const Event& e);     // PENDING: change key; assigned: urgency only
    void applyRobotOffline(const Event& e);   // its request goes back to PENDING, work kept
    void applyRobotOnline(const Event& e);

    World&          world;
    IndexedMaxHeap& pending;
    Logger&         log;
    int             reassignments = 0;
};

#endif // RESQGRID_EVENT_PROCESSOR_H
