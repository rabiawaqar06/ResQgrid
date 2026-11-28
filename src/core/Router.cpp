// File:    src/core/Router.cpp
// Owner:   Rabia
// Purpose: Dijkstra over open roads and building routes from its result.
#include "Router.h"

Router::Router(const Environment& environment) : env(environment) {}

void Router::run(int s) {
    src = s;
    runCount++;

    int n = env.locationCount();
    dist.assign(n, INF_DIST);
    predLoc.assign(n, NO_INDEX);
    predConn.assign(n, NO_INDEX);
    heap.clear();

    dist[s] = 0;
    DistEntry cur;
    cur.dist = 0;
    cur.node = s;
    heap.push(cur);

    while (heap.popMin(cur)) {
        int u = cur.node;
        int d = cur.dist;
        if (d > dist[u]) {
            continue;   // skip old heap entry
        }
        const LinkedList<AdjEntry>::Node* p = env.neighbours(u).first();
        while (p != nullptr) {
            int v = p->value.neighbour;
            int c = p->value.conn;
            if (env.isOpen(c) && d + env.connections[c].cost < dist[v]) {
                dist[v] = d + env.connections[c].cost;
                predLoc[v] = u;
                predConn[v] = c;
                DistEntry next;
                next.dist = dist[v];
                next.node = v;
                heap.push(next);
            }
            p = p->next;
        }
    }
}

int Router::distanceTo(int loc) const {
    if (dist.size() == 0) {
        return INF_DIST;    // no run yet
    }
    return dist[loc];
}

bool Router::reachable(int loc) const {
    return distanceTo(loc) < INF_DIST;
}

bool Router::routeFrom(int start, Queue<int>& out) const {
    out.clear();
    if (!reachable(start)) {
        return false;
    }
    // pred[] points towards the source, so this is already travel order
    int cur = start;
    while (cur != src) {
        out.enqueue(predConn[cur]);
        cur = predLoc[cur];
    }
    return true;
}

bool Router::routeTo(int target, Queue<int>& out) const {
    out.clear();
    if (!reachable(target)) {
        return false;
    }
    // collect target -> source, then enqueue backwards
    DynamicArray<int> back;
    int cur = target;
    while (cur != src) {
        back.push_back(predConn[cur]);
        cur = predLoc[cur];
    }
    for (int i = back.size() - 1; i >= 0; i--) {
        out.enqueue(back[i]);
    }
    return true;
}

int Router::nearestOpenCharger() const {
    int best = NO_INDEX;
    for (int i = 0; i < env.chargers.size(); i++) {
        int loc = env.chargers[i];
        if (!env.isOpenCharger(loc) || !reachable(loc)) {
            continue;
        }
        if (best == NO_INDEX || dist[loc] < dist[best]) {
            best = loc;
        } else if (dist[loc] == dist[best] && env.locations[loc].id < env.locations[best].id) {
            best = loc;     // tie: smaller location ID
        }
    }
    return best;
}

Str Router::routeToString(int start, const Queue<int>& route) const {
    Str s = to_string(env.locations[start].id);
    int cur = start;
    const LinkedList<int>::Node* p = route.first();
    while (p != nullptr) {
        cur = env.connections[p->value].other(cur);
        s += "-" + to_string(env.locations[cur].id);
        p = p->next;
    }
    return s;
}
