// File:    src/core/Rerouter.h
// Owner:   Rabia
// Purpose: Phase 3, run by Simulation only when a road or station changed:
//          scan the robots in ID order and fix the ones that are affected.
//
// For each TRAVELLING or RETURNING robot:
//   * on the blocked road        -> turn back (walking back costs battery), reroute
//   * blocked road later on      -> reroute from the next location
//   * no feasible route          -> request back to PENDING (a reassignment),
//                                   robot AVAILABLE, or RETURNING if battery is low
// A charger going down is handled the same way for robots heading to it or
// charging there. Log: REROUTE robot=1 on=4 back_to=2 route=2-4-7-5 cost=9
#ifndef RESQGRID_REROUTER_H
#define RESQGRID_REROUTER_H

#include "World.h"
#include "Router.h"
#include "../containers/IndexedMaxHeap.h"
#include "../output/Logger.h"

class Rerouter {
public:
    Rerouter(World& world, Router& router, IndexedMaxHeap& pending, Logger& log);

    void rerouteAffected();

    int rerouteCount() const      { return reroutes; }
    int reassignmentCount() const { return reassignments; }

private:
    bool routeBlocked(const Robot& r) const;    // current road or a later one is BLOCKED
    bool chargerDown(const Robot& r) const;     // its charger is no longer open
    bool needsReroute(const Robot& r) const;
    void rerouteMoving(Robot& r);

    void turnBack(Robot& r);
    bool replan(Robot& r);                      // false if there is no feasible route
    bool planToRequest(Robot& r, int from, int extra, int& cost);
    bool planToCharger(Robot& r, int from, int extra, int& cost);

    void releaseRequest(Robot& r);
    void stepOffRoad(Robot& r);
    void freeRobot(Robot& r);

    World&          world;
    Router&         router;
    IndexedMaxHeap& pending;
    Logger&         log;
    int reroutes = 0;
    int reassignments = 0;
};

#endif // RESQGRID_REROUTER_H
