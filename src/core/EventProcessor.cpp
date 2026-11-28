// File:    src/core/EventProcessor.cpp
// Owner:   Rabia
// Purpose: Applying the dynamic events (phase 1).
#include "EventProcessor.h"

// "(2-5)": the location IDs at both ends of road c, for the log
static Str roadEnds(const World& world, int c) {
    const Connection& road = world.env.connections[c];
    return "(" + to_string(world.env.locations[road.a].id) + "-"
         + to_string(world.env.locations[road.b].id) + ")";
}

EventProcessor::EventProcessor(World& w, IndexedMaxHeap& p, Logger& l)
    : world(w), pending(p), log(l) {}

bool EventProcessor::applyEventsAt(int t) {
    world.networkChangedThisStep = false;

    // "<=" so an event can never get stuck behind the cursor
    while (world.nextEvent < world.events.size() && world.events[world.nextEvent].time <= t) {
        const Event& e = world.events[world.nextEvent];
        if (e.type == EventType::BLOCK) {
            applyBlock(e);
        } else if (e.type == EventType::UNBLOCK) {
            applyUnblock(e);
        } else if (e.type == EventType::STATION_DOWN) {
            applyStationDown(e);
        } else if (e.type == EventType::STATION_UP) {
            applyStationUp(e);
        } else if (e.type == EventType::SET_URGENCY) {
            applySetUrgency(e);
        } else if (e.type == EventType::ROBOT_OFFLINE) {
            applyRobotOffline(e);
        } else {
            applyRobotOnline(e);
        }
        world.nextEvent++;
    }
    return world.networkChangedThisStep;
}

void EventProcessor::applyBlock(const Event& e) {
    if (!world.env.block(e.refIndex)) {
        log.warning("BLOCK connection=" + to_string(e.refId) + " ignored: already blocked");
        return;
    }
    log.event(e.type, e.refId, roadEnds(world, e.refIndex));
    world.networkChangedThisStep = true;
}

void EventProcessor::applyUnblock(const Event& e) {
    if (!world.env.unblock(e.refIndex)) {
        log.warning("UNBLOCK connection=" + to_string(e.refId) + " ignored: already open");
        return;
    }
    log.event(e.type, e.refId, roadEnds(world, e.refIndex));
    world.networkChangedThisStep = true;
}

// a robot charging here stops; the Rerouter sends it elsewhere in phase 3
void EventProcessor::applyStationDown(const Event& e) {
    if (!world.env.setStationOpen(e.refIndex, false)) {
        log.warning("STATION_DOWN location=" + to_string(e.refId) + " ignored: already down");
        return;
    }
    log.event(e.type, e.refId, "");
    world.networkChangedThisStep = true;
}

void EventProcessor::applyStationUp(const Event& e) {
    if (!world.env.setStationOpen(e.refIndex, true)) {
        log.warning("STATION_UP location=" + to_string(e.refId) + " ignored: already open");
        return;
    }
    log.event(e.type, e.refId, "");
    world.networkChangedThisStep = true;
}

void EventProcessor::applySetUrgency(const Event& e) {
    Request& q = world.requests[e.refIndex];
    if (q.isFinished()) {
        log.warning("SET_URGENCY request=" + to_string(e.refId) + " ignored: already " + toString(q.state));
        return;
    }
    q.urgency = e.value;
    log.event(e.type, e.refId, "urgency=" + to_string(e.value));

    // only a waiting request moves in the heap (no pre-emption). A request not
    // reported yet is not in the heap, so changeKey does nothing for it.
    if (q.state == RequestState::PENDING) {
        pending.changeKey(e.refIndex, q.priorityKey(world.params.agingInterval));
    }
}

void EventProcessor::applyRobotOffline(const Event& e) {
    Robot& r = world.robots[e.refIndex];
    if (r.state == RobotState::OFFLINE) {
        log.warning("ROBOT_OFFLINE robot=" + to_string(e.refId) + " ignored: already offline");
        return;
    }
    log.event(e.type, e.refId, "");
    RobotState old = r.state;
    r.setState(RobotState::OFFLINE);
    log.robotState(r.id, old, RobotState::OFFLINE);

    // a robot on a road just stays there until ROBOT_ONLINE
    r.route.clear();
    r.targetLocation = NO_INDEX;
    if (r.assignedRequest == NO_INDEX) {
        return;
    }

    // the request waits again; remainingWork is kept so the next robot continues
    int qi = r.assignedRequest;
    Request& q = world.requests[qi];
    q.setState(RequestState::PENDING);
    q.assignedRobot = NO_INDEX;
    r.assignedRequest = NO_INDEX;
    pending.insert(qi, q.priorityKey(world.params.agingInterval), q.id);
    reassignments++;
    log.release(q.id, r.id, "offline");
}

void EventProcessor::applyRobotOnline(const Event& e) {
    Robot& r = world.robots[e.refIndex];
    if (r.state != RobotState::OFFLINE) {
        log.warning("ROBOT_ONLINE robot=" + to_string(e.refId) + " ignored: robot is not offline");
        return;
    }
    log.event(e.type, e.refId, "");
    r.setState(RobotState::AVAILABLE);
    log.robotState(r.id, RobotState::OFFLINE, RobotState::AVAILABLE);

    // it comes back at the location it last left, so it can be planned from
    r.onConn = NO_INDEX;
    r.progress = 0;
}
