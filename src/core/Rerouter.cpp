// File:    src/core/Rerouter.cpp
// Owner:   Rabia
// Purpose: Rerouting robots after road or station changes (phase 3).
#include "Rerouter.h"

Rerouter::Rerouter(World& w, Router& r, IndexedMaxHeap& p, Logger& l)
    : world(w), router(r), pending(p), log(l) {}

void Rerouter::rerouteAffected() {
    for (int i = 0; i < world.robotsById.size(); i++) {
        Robot& r = world.robots[world.robotsById[i]];
        if (r.state == RobotState::RECHARGING) {
            // its station went down: go to another open charger
            if (chargerDown(r) && !replan(r)) {
                log.warning("robot=" + to_string(r.id) + " station is down and no other charger can be reached");
            }
        } else if (r.isMoving() && needsReroute(r)) {
            rerouteMoving(r);
        }
    }
}

bool Rerouter::routeBlocked(const Robot& r) const {
    if (r.onConn != NO_INDEX && !world.env.isOpen(r.onConn)) {
        return true;
    }
    const LinkedList<int>::Node* p = r.route.first();
    while (p != nullptr) {
        if (!world.env.isOpen(p->value)) {
            return true;
        }
        p = p->next;
    }
    return false;
}

bool Rerouter::chargerDown(const Robot& r) const {
    if (r.state == RobotState::RECHARGING) {
        return !world.env.isOpenCharger(r.location);
    }
    if (r.state == RobotState::RETURNING && r.targetLocation != NO_INDEX) {
        return !world.env.isOpenCharger(r.targetLocation);
    }
    return false;
}

bool Rerouter::needsReroute(const Robot& r) const {
    // a RETURNING robot that was stopped earlier, standing short of its charger
    bool stuck = r.state == RobotState::RETURNING && r.onConn == NO_INDEX
                 && r.route.isEmpty() && r.location != r.targetLocation;
    return routeBlocked(r) || chargerDown(r) || stuck;
}

void Rerouter::rerouteMoving(Robot& r) {
    bool turned = false;
    if (r.onConn != NO_INDEX && !world.env.isOpen(r.onConn)) {
        turnBack(r);
        turned = true;
    }
    if (replan(r)) {
        return;
    }
    if (r.state == RobotState::TRAVELLING) {
        releaseRequest(r);
        return;
    }
    // RETURNING with no charger in reach: wait and try again at the next change
    if (turned) {
        r.route.clear();
    }
    log.warning("robot=" + to_string(r.id) + " has no route to an open charger, waiting");
}

// Turn around on the closed road and walk back to where it came from.
// Movement then walks it back, so this costs real steps and battery.
void Rerouter::turnBack(Robot& r) {
    if (r.progress == 0) {
        r.onConn = NO_INDEX;    // had not left the location yet
        return;
    }
    const Connection& road = world.env.connections[r.onConn];
    r.location = road.other(r.location);
    r.progress = road.cost - r.progress;
}

bool Rerouter::replan(Robot& r) {
    // plan from the location the robot reaches next; on a road, the rest of
    // that road ("extra") also needs battery
    int from = r.location;
    int extra = 0;
    bool walkingBack = false;
    if (r.onConn != NO_INDEX) {
        const Connection& road = world.env.connections[r.onConn];
        from = road.other(r.location);
        extra = road.cost - r.progress;
        walkingBack = !world.env.isOpen(r.onConn);
    }

    int cost = 0;
    bool found = false;
    if (r.state == RobotState::TRAVELLING) {
        found = planToRequest(r, from, extra, cost);
    } else {
        found = planToCharger(r, from, extra, cost);
    }
    if (!found) {
        return false;
    }

    reroutes++;
    int onId = NO_INDEX;
    int backId = NO_INDEX;
    if (walkingBack) {
        onId = world.env.connections[r.onConn].id;
        backId = world.env.locations[from].id;
    }
    log.reroute(r.id, onId, backId, router.routeToString(from, r.route), cost);
    return true;
}

// one run from the request gives the robot's distance and the charger reserve
bool Rerouter::planToRequest(Robot& r, int from, int extra, int& cost) {
    const Request& q = world.requests[r.assignedRequest];
    router.run(q.location);
    if (!router.reachable(from)) {
        return false;
    }
    cost = router.distanceTo(from);
    int reserve = 0;
    int charger = router.nearestOpenCharger();
    if (charger != NO_INDEX) {
        reserve = router.distanceTo(charger);
    }
    int need = world.params.batteryPerCostUnit * (extra + cost + reserve)
             + world.params.batteryPerWorkStep * q.remainingWork;
    if (r.battery < need) {
        return false;
    }
    router.routeFrom(from, r.route);
    return true;
}

bool Rerouter::planToCharger(Robot& r, int from, int extra, int& cost) {
    router.run(from);
    int charger = router.nearestOpenCharger();
    if (charger == NO_INDEX) {
        return false;
    }
    cost = router.distanceTo(charger);
    if (r.battery < world.params.batteryPerCostUnit * (extra + cost)) {
        return false;
    }
    router.routeTo(charger, r.route);
    r.targetLocation = charger;
    if (r.state == RobotState::RECHARGING) {
        r.setState(RobotState::RETURNING);
        log.robotState(r.id, RobotState::RECHARGING, RobotState::RETURNING, world.env.locations[charger].id);
    }
    return true;
}

// a TRAVELLING robot with no feasible route gives its request back
void Rerouter::releaseRequest(Robot& r) {
    stepOffRoad(r);
    r.route.clear();
    r.targetLocation = NO_INDEX;

    int qi = r.assignedRequest;
    Request& q = world.requests[qi];
    q.setState(RequestState::PENDING);      // remainingWork is kept
    q.assignedRobot = NO_INDEX;
    r.assignedRequest = NO_INDEX;
    pending.insert(qi, q.priorityKey(world.params.agingInterval), q.id);
    reassignments++;
    log.release(q.id, r.id, "no_route");

    freeRobot(r);
}

// finish the current road at once, so the robot stands at a real location
// (battery and distance are charged for those units)
void Rerouter::stepOffRoad(Robot& r) {
    if (r.onConn == NO_INDEX) {
        return;
    }
    const Connection& road = world.env.connections[r.onConn];
    int units = road.cost - r.progress;
    int used = world.params.batteryPerCostUnit * units;
    if (used > r.battery) {
        used = r.battery;   // battery never below 0
    }
    r.battery -= used;
    r.batteryUsed += used;
    r.distanceTravelled += units;
    r.location = road.other(r.location);
    r.onConn = NO_INDEX;
    r.progress = 0;
}

// low battery: go to a charger if one is in reach; otherwise AVAILABLE
void Rerouter::freeRobot(Robot& r) {
    bool low = r.battery * 100 < world.params.lowBatteryPercent * r.maxBattery;
    if (low) {
        router.run(r.location);
        int charger = router.nearestOpenCharger();
        if (charger != NO_INDEX && r.battery >= world.params.batteryPerCostUnit * router.distanceTo(charger)) {
            router.routeTo(charger, r.route);
            r.setState(RobotState::RETURNING);
            r.targetLocation = charger;
            log.robotState(r.id, RobotState::TRAVELLING, RobotState::RETURNING, world.env.locations[charger].id);
            return;
        }
    }
    r.setState(RobotState::AVAILABLE);
    log.robotState(r.id, RobotState::TRAVELLING, RobotState::AVAILABLE);
}
