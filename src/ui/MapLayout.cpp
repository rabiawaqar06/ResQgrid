// File:    src/ui/MapLayout.cpp
// Owner:   Rabia (GUI)
// Purpose: Deterministic force-directed layout of the map.
#include "MapLayout.h"
#include <cmath>

void MapLayout::compute(const Environment& env) {
    int n = env.locationCount();
    pos.assign(n, sf::Vector2f(0.f, 0.f));
    minPos = sf::Vector2f(0.f, 0.f);
    maxPos = sf::Vector2f(0.f, 0.f);
    findLanes(env);
    if (n == 0) {
        return;
    }
    startOnGrid(n);

    double k = std::sqrt(1.0 / n);      // ideal distance between neighbours
    int iterations = 300;
    if (n > 300) {
        iterations = 100;               // big maps: the grid start is already good
    }
    for (int it = 0; it < iterations; it++) {
        double temp = 0.1 * (1.0 - (double)it / iterations);
        forceStep(env, k, temp);
    }
    scaleToWorld(env, k);
}

void MapLayout::startOnGrid(int n) {
    int cols = (int)std::ceil(std::sqrt((double)n));
    x.assign(n, 0.0);
    y.assign(n, 0.0);
    for (int i = 0; i < n; i++) {
        x[i] = (double)(i % cols) / cols;
        y[i] = (double)(i / cols) / cols;
    }
}

void MapLayout::forceStep(const Environment& env, double k, double temp) {
    int n = x.size();
    dx.assign(n, 0.0);
    dy.assign(n, 0.0);
    double cutoff2 = 9.0 * k * k;       // locations further than 3k don't push

    // every pair of nearby locations pushes apart
    for (int i = 0; i < n; i++) {
        for (int j = i + 1; j < n; j++) {
            double ddx = x[i] - x[j];
            double ddy = y[i] - y[j];
            double d2 = ddx * ddx + ddy * ddy;
            if (d2 > cutoff2) {
                continue;
            }
            if (d2 < 1e-12) {
                ddx = 1e-6 * (j - i);   // same spot: push apart in a fixed direction
                ddy = 1e-6;
                d2 = ddx * ddx + ddy * ddy;
            }
            double f = k * k / d2;
            dx[i] += ddx * f;
            dy[i] += ddy * f;
            dx[j] -= ddx * f;
            dy[j] -= ddy * f;
        }
    }

    // every road pulls its two ends together
    for (int c = 0; c < env.connectionCount(); c++) {
        int a = env.connections[c].a;
        int b = env.connections[c].b;
        double ddx = x[a] - x[b];
        double ddy = y[a] - y[b];
        double f = std::sqrt(ddx * ddx + ddy * ddy) / k;
        dx[a] -= ddx * f;
        dy[a] -= ddy * f;
        dx[b] += ddx * f;
        dy[b] += ddy * f;
    }

    // move each location, but never further than the temperature
    for (int i = 0; i < n; i++) {
        double len = std::sqrt(dx[i] * dx[i] + dy[i] * dy[i]);
        if (len > 0.0) {
            double step = len;
            if (step > temp) {
                step = temp;
            }
            x[i] += dx[i] / len * step;
            y[i] += dy[i] / len * step;
        }
    }
}

void MapLayout::scaleToWorld(const Environment& env, double k) {
    int n = x.size();
    double total = 0.0;
    for (int c = 0; c < env.connectionCount(); c++) {
        int a = env.connections[c].a;
        int b = env.connections[c].b;
        total += std::sqrt((x[a] - x[b]) * (x[a] - x[b]) + (y[a] - y[b]) * (y[a] - y[b]));
    }
    double avg = k;
    if (env.connectionCount() > 0 && total > 0.0) {
        avg = total / env.connectionCount();
    }
    double scale = 120.0 / avg;

    for (int i = 0; i < n; i++) {
        pos[i] = sf::Vector2f((float)(x[i] * scale), (float)(y[i] * scale));
        if (i == 0 || pos[i].x < minPos.x) {
            minPos.x = pos[i].x;
        }
        if (i == 0 || pos[i].y < minPos.y) {
            minPos.y = pos[i].y;
        }
        if (i == 0 || pos[i].x > maxPos.x) {
            maxPos.x = pos[i].x;
        }
        if (i == 0 || pos[i].y > maxPos.y) {
            maxPos.y = pos[i].y;
        }
    }
}

// parallel roads (same two ends) get lanes 0, +1, -1, +2 ... so both stay visible
void MapLayout::findLanes(const Environment& env) {
    int m = env.connectionCount();
    lane.assign(m, 0);
    minCost = 1;
    maxCost = 1;
    for (int c = 0; c < m; c++) {
        const Connection& road = env.connections[c];
        if (c == 0 || road.cost < minCost) {
            minCost = road.cost;
        }
        if (c == 0 || road.cost > maxCost) {
            maxCost = road.cost;
        }
        int before = 0;
        for (int j = 0; j < c; j++) {
            const Connection& other = env.connections[j];
            bool same = (other.a == road.a && other.b == road.b) || (other.a == road.b && other.b == road.a);
            if (same) {
                before++;
            }
        }
        if (before % 2 == 1) {
            lane[c] = (before + 1) / 2;
        } else {
            lane[c] = -(before / 2);
        }
    }
}

sf::Vector2f MapLayout::laneShift(const Environment& env, int c) const {
    if (lane[c] == 0) {
        return sf::Vector2f(0.f, 0.f);
    }
    // always measured from the lower location index, so both directions agree
    int a = env.connections[c].a;
    int b = env.connections[c].b;
    if (b < a) {
        int t = a;
        a = b;
        b = t;
    }
    sf::Vector2f d = pos[b] - pos[a];
    float len = std::sqrt(d.x * d.x + d.y * d.y);
    if (len < 0.001f) {
        return sf::Vector2f(0.f, 0.f);
    }
    return sf::Vector2f(-d.y / len, d.x / len) * (14.f * lane[c]);
}
