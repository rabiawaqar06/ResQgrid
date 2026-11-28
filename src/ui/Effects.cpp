// File:    src/ui/Effects.cpp
// Owner:   Rabia (GUI)
// Purpose: Reading log lines ("t=4 EVENT BLOCK connection=4 (2-5)") into effects.
#include "Effects.h"
#include "Theme.h"
#include "../core/ScenarioLoader.h"

const int MAX_TOASTS = 5;
const float TOAST_LIFE = 4.f;

// the word after "key=" in the line ("" if missing)
static Str valueOf(const Str& line, const Str& key) {
    size_t p = line.find(" " + key + "=");
    if (p == Str::npos) {
        return "";
    }
    p += key.size() + 2;
    size_t end = line.find(' ', p);
    if (end == Str::npos) {
        end = line.size();
    }
    return line.substr(p, end - p);
}

// the file ID after "key=" turned into an index with one of the World's maps
static int indexOf(const Str& line, const Str& key, const HashMap<int>& map) {
    int id = 0;
    int index = NO_INDEX;
    if (!ScenarioLoader::parseInt(valueOf(line, key), id) || !map.find(id, index)) {
        return NO_INDEX;
    }
    return index;
}

// "2-4-7-5" -> location indices
static void readPath(const Str& route, const World& world, DynamicArray<int>& out) {
    out.clear();
    Str part = "";
    for (int i = 0; i <= (int)route.size(); i++) {
        if (i == (int)route.size() || route[i] == '-') {
            int id = 0;
            int loc = NO_INDEX;
            if (ScenarioLoader::parseInt(part, id) && world.locIndex.find(id, loc)) {
                out.push_back(loc);
            }
            part = "";
        } else {
            part += route[i];
        }
    }
}

void Effects::clear() {
    list.clear();
    toasts.clear();
}

void Effects::add(int kind, int index, float life) {
    if (index == NO_INDEX) {
        return;
    }
    Effect e;
    e.kind = kind;
    e.index = index;
    e.life = life;
    list.push_back(e);
}

void Effects::addToast(const Str& text, sf::Color color) {
    Toast t;
    t.text = text;
    t.color = color;
    toasts.push_back(t);
    if (toasts.size() > MAX_TOASTS) {
        // drop the oldest
        DynamicArray<Toast> keep;
        for (int i = 1; i < toasts.size(); i++) {
            keep.push_back(toasts[i]);
        }
        toasts = keep;
    }
}

void Effects::addFromLine(const Str& line, const World& world) {
    Str body = line.substr(line.find(' ') + 1);     // drop "t=4 "
    sf::Color color = logColor(line);

    if (body.compare(0, 6, "EVENT ") == 0) {
        addToast(body, color);
        if (body.compare(6, 6, "BLOCK ") == 0) {
            add(FX_ROAD_BLOCK, indexOf(line, "connection", world.connIndex), 3.f);
        } else if (body.compare(6, 8, "UNBLOCK ") == 0) {
            add(FX_ROAD_OPEN, indexOf(line, "connection", world.connIndex), 3.f);
        } else if (body.compare(6, 13, "STATION_DOWN ") == 0) {
            add(FX_STATION_DOWN, indexOf(line, "location", world.locIndex), 2.5f);
        } else if (body.compare(6, 11, "STATION_UP ") == 0) {
            add(FX_STATION_UP, indexOf(line, "location", world.locIndex), 2.5f);
        } else if (body.compare(6, 12, "SET_URGENCY ") == 0) {
            add(FX_URGENCY, indexOf(line, "request", world.requestIndex), 2.5f);
        } else if (body.compare(6, 14, "ROBOT_OFFLINE ") == 0) {
            add(FX_ROBOT_OFF, indexOf(line, "robot", world.robotIndex), 2.5f);
        } else if (body.compare(6, 13, "ROBOT_ONLINE ") == 0) {
            add(FX_ROBOT_ON, indexOf(line, "robot", world.robotIndex), 2.5f);
        }
    } else if (body.compare(0, 8, "REROUTE ") == 0) {
        addToast(body, color);
        add(FX_REROUTE, indexOf(line, "robot", world.robotIndex), 3.5f);
        if (list.size() > 0 && list[list.size() - 1].kind == FX_REROUTE) {
            readPath(valueOf(line, "route"), world, list[list.size() - 1].path);
        }
    } else if (body.compare(0, 7, "ASSIGN ") == 0) {
        add(FX_ASSIGN, indexOf(line, "robot", world.robotIndex), 1.8f);
        if (list.size() > 0 && list[list.size() - 1].kind == FX_ASSIGN) {
            readPath(valueOf(line, "route"), world, list[list.size() - 1].path);
        }
    } else if (body.compare(0, 9, "COMPLETE ") == 0) {
        add(FX_COMPLETE, indexOf(line, "request", world.requestIndex), 2.5f);
    } else if (body.compare(0, 5, "FAIL ") == 0) {
        add(FX_FAIL, indexOf(line, "request", world.requestIndex), 3.f);
    } else if (body.compare(0, 8, "RELEASE ") == 0) {
        addToast(body, color);
    } else if (body.compare(0, 5, "WARN ") == 0 && body.find("ignored") != Str::npos) {
        addToast(body, color);      // redundant events
    }
}

void Effects::update(float dt) {
    DynamicArray<Effect> keep;
    for (int i = 0; i < list.size(); i++) {
        list[i].age += dt;
        if (list[i].age < list[i].life) {
            keep.push_back(list[i]);
        }
    }
    list = keep;

    DynamicArray<Toast> keepToasts;
    for (int i = 0; i < toasts.size(); i++) {
        toasts[i].age += dt;
        if (toasts[i].age < TOAST_LIFE) {
            keepToasts.push_back(toasts[i]);
        }
    }
    toasts = keepToasts;
}

float Effects::strength(int kind, int index) const {
    float best = 0.f;
    for (int i = 0; i < list.size(); i++) {
        if (list[i].kind == kind && list[i].index == index) {
            float s = 1.f - list[i].age / list[i].life;
            if (s > best) {
                best = s;
            }
        }
    }
    return best;
}
