// File:    src/ui/MapView.cpp
// Owner:   Rabia (GUI)
// Purpose: Drawing the map and picking things on it.
#include "MapView.h"
#include "Theme.h"
#include "UiDraw.h"
#include <cmath>

const float TILE = 120.f;

static float bigger(float a, float b) {
    if (a > b) {
        return a;
    }
    return b;
}

static float smaller(float a, float b) {
    if (a < b) {
        return a;
    }
    return b;
}

// ------------------------------------------------------------ positions

// a point `units` along road c, starting from location `from`
static sf::Vector2f onRoad(const Session& s, int c, int from, int units) {
    const Environment& env = s.world().env;
    const Connection& road = env.connections[c];
    sf::Vector2f shift = s.layout.laneShift(env, c);
    sf::Vector2f a = s.layout.pos[from] + shift;
    sf::Vector2f b = s.layout.pos[road.other(from)] + shift;
    return lerp(a, b, (float)units / road.cost);
}

static sf::Vector2f placeOf(const Session& s, int loc, int conn, int prog) {
    if (conn == NO_INDEX) {
        return s.layout.pos[loc];
    }
    return onRoad(s, conn, loc, prog);
}

static bool adjacent(const Environment& env, int a, int b) {
    const LinkedList<AdjEntry>::Node* p = env.neighbours(a).first();
    while (p != nullptr) {
        if (p->value.neighbour == b) {
            return true;
        }
        p = p->next;
    }
    return false;
}

// robots standing on the same location sit around it in a small ring
static sf::Vector2f slotShift(int slot, int count) {
    if (slot < 0) {
        return sf::Vector2f(0.f, 0.f);
    }
    int ring = count;
    if (ring < 6) {
        ring = 6;
    }
    float angle = 0.8f + slot * (6.2832f / ring);
    return sf::Vector2f(std::cos(angle) * 26.f, std::sin(angle) * 26.f);
}

sf::Vector2f MapView::movingPos(const Session& s, int ri) const {
    const Robot& r = s.world().robots[ri];
    sf::Vector2f p1 = placeOf(s, r.location, r.onConn, r.progress);
    if (anim >= 1.f || ri >= s.prevLoc.size()) {
        return p1;
    }
    int loc0 = s.prevLoc[ri];
    int conn0 = s.prevConn[ri];
    sf::Vector2f p0 = placeOf(s, loc0, conn0, s.prevProg[ri]);

    // still on the same road (also when it turned back on it), or left from the same node
    if ((conn0 != NO_INDEX && conn0 == r.onConn) || loc0 == r.location) {
        return lerp(p0, p1, anim);
    }
    // otherwise it must have passed exactly one node: the robot's new `location`
    bool viaNode = false;
    if (conn0 != NO_INDEX) {
        viaNode = s.world().env.connections[conn0].other(loc0) == r.location;
    } else {
        viaNode = adjacent(s.world().env, loc0, r.location);
    }
    if (!viaNode) {
        return p1;                      // crossed more than one road: jump, don't guess
    }
    sf::Vector2f corner = s.layout.pos[r.location];
    float l1 = length(corner - p0);
    float l2 = length(p1 - corner);
    float d = anim * (l1 + l2);
    if (d <= l1 && l1 > 0.001f) {
        return lerp(p0, corner, d / l1);
    }
    if (l2 < 0.001f) {
        return p1;
    }
    return lerp(corner, p1, (d - l1) / l2);
}

sf::Vector2f MapView::robotPos(const Session& s, int ri) const {
    sf::Vector2f shift(0.f, 0.f);
    if (curSlot[ri] >= 0) {
        shift = slotShift(curSlot[ri], curCount[s.world().robots[ri].location]);
    }
    if (anim < 1.f) {
        // blend from the ring spot it had before the step
        sf::Vector2f before(0.f, 0.f);
        if (prevSlot[ri] >= 0) {
            before = slotShift(prevSlot[ri], prevCount[s.prevLoc[ri]]);
        }
        shift = lerp(before, shift, anim);
    }
    return movingPos(s, ri) + shift;
}

void MapView::placeRobots(const Session& s) {
    const World& w = s.world();
    int n = w.robots.size();
    curSlot.assign(n, -1);
    prevSlot.assign(n, -1);
    curCount.assign(w.env.locationCount(), 0);
    prevCount.assign(w.env.locationCount(), 0);
    for (int i = 0; i < w.robotsById.size(); i++) {
        int ri = w.robotsById[i];
        const Robot& r = w.robots[ri];
        if (r.onConn == NO_INDEX) {
            curSlot[ri] = curCount[r.location];
            curCount[r.location]++;
        }
        if (ri < s.prevConn.size() && s.prevConn[ri] == NO_INDEX) {
            prevSlot[ri] = prevCount[s.prevLoc[ri]];
            prevCount[s.prevLoc[ri]]++;
        }
    }
}

void MapView::placeRequests(const Session& s, const Effects& fx) {
    const World& w = s.world();
    int q = w.requests.size();
    reqPos.assign(q, sf::Vector2f(0.f, 0.f));
    reqShown.assign(q, 0);
    DynamicArray<int> count;
    count.assign(w.env.locationCount(), 0);
    DynamicArray<int> slot;
    slot.assign(q, 0);
    for (int i = 0; i < q; i++) {
        const Request& r = w.requests[i];
        bool fading = fx.strength(FX_COMPLETE, i) > 0.f || fx.strength(FX_FAIL, i) > 0.f;
        if (r.reported && (!r.isFinished() || fading)) {
            reqShown[i] = 1;
            slot[i] = count[r.location];
            count[r.location]++;
        }
    }
    for (int i = 0; i < q; i++) {
        if (reqShown[i]) {
            int loc = w.requests[i].location;
            float x = (slot[i] - (count[loc] - 1) / 2.f) * 22.f;
            reqPos[i] = s.layout.pos[loc] + sf::Vector2f(x, -NODE_SIZE * 1.0f);
        }
    }
}

bool MapView::onScreen(sf::Vector2f p, float margin) const {
    return p.x > seen.position.x - margin && p.y > seen.position.y - margin
        && p.x < seen.position.x + seen.size.x + margin && p.y < seen.position.y + seen.size.y + margin;
}

// ------------------------------------------------------------ drawing

void MapView::draw(sf::RenderWindow& window, const Session& s, const Assets& assets, const Camera& cam,
                   const Effects& fx, Selection sel, Selection hover, float animFraction, float clockTime) {
    ppu = cam.pixelsPerUnit();
    detailed = NODE_SIZE * ppu >= 14.f;
    anim = animFraction;
    clock = clockTime;
    seen = cam.visibleWorld();
    placeRobots(s);
    placeRequests(s, fx);

    window.setView(cam.view);
    drawGround(window, s);
    drawRoads(window, s, fx);
    drawRouteEffects(window, s, fx);
    if (sel.kind == SEL_ROBOT) {
        drawPlannedRoute(window, s, sel.index);
    }
    drawLocations(window, s, assets, fx, sel, hover);
    drawRequests(window, s, assets, fx, sel, hover);
    drawRobots(window, s, assets, fx, sel, hover);
}

void MapView::drawGround(sf::RenderWindow& window, const Session& s) {
    sf::Vector2f lo = s.layout.minPos - sf::Vector2f(180.f, 180.f);
    sf::Vector2f hi = s.layout.maxPos + sf::Vector2f(180.f, 180.f);
    sf::RectangleShape ground(hi - lo);
    ground.setPosition(lo);
    ground.setFillColor(GROUND_A);
    ground.setOutlineThickness(3.f / ppu);
    ground.setOutlineColor(GROUND_EDGE);
    window.draw(ground);

    if (TILE * ppu < 10.f) {
        return;                         // tiles too small to see
    }
    // a soft checkerboard, like grass blocks seen from above
    sf::VertexArray tiles(sf::PrimitiveType::Triangles);
    int tx0 = (int)std::floor((bigger(lo.x, seen.position.x) - lo.x) / TILE);
    int ty0 = (int)std::floor((bigger(lo.y, seen.position.y) - lo.y) / TILE);
    int tx1 = (int)std::ceil((smaller(hi.x, seen.position.x + seen.size.x) - lo.x) / TILE);
    int ty1 = (int)std::ceil((smaller(hi.y, seen.position.y + seen.size.y) - lo.y) / TILE);
    for (int ty = ty0; ty < ty1; ty++) {
        for (int tx = tx0; tx < tx1; tx++) {
            if ((tx + ty) % 2 == 1) {
                sf::Vector2f c = lo + sf::Vector2f((tx + 0.5f) * TILE, (ty + 0.5f) * TILE);
                if (c.x + TILE / 2 <= hi.x && c.y + TILE / 2 <= hi.y) {
                    addSquare(tiles, c, TILE, GROUND_B);
                }
            }
        }
    }
    window.draw(tiles);
}

void MapView::drawRoads(sf::RenderWindow& window, const Session& s, const Effects& fx) {
    const Environment& env = s.world().env;
    sf::VertexArray roads(sf::PrimitiveType::Triangles);
    sf::VertexArray glow(sf::PrimitiveType::Triangles);
    float width = ROAD_WIDTH;
    if (width * ppu < 2.f) {
        width = 2.f / ppu;              // never thinner than 2 pixels
    }
    float pulse = 0.5f + 0.5f * std::sin(clock * 14.f);

    for (int c = 0; c < env.connectionCount(); c++) {
        const Connection& road = env.connections[c];
        sf::Vector2f shift = s.layout.laneShift(env, c);
        sf::Vector2f a = s.layout.pos[road.a] + shift;
        sf::Vector2f b = s.layout.pos[road.b] + shift;

        // flash when this step's log said BLOCK / UNBLOCK for this road
        float closed = fx.strength(FX_ROAD_BLOCK, c);
        float opened = fx.strength(FX_ROAD_OPEN, c);
        if (closed > 0.f) {
            addThickLine(glow, a, b, width * 4.f, withAlpha(BAD_COLOR, closed * (0.3f + 0.7f * pulse)));
        }
        if (opened > 0.f) {
            addThickLine(glow, a, b, width * 4.f, withAlpha(GOOD_COLOR, opened * (0.3f + 0.7f * pulse)));
        }

        if (road.status == ConnStatus::OPEN) {
            float t = 0.f;
            if (s.layout.maxCost > s.layout.minCost) {
                t = (float)(road.cost - s.layout.minCost) / (s.layout.maxCost - s.layout.minCost);
            }
            addThickLine(roads, a, b, width, mix(ROAD_LIGHT, ROAD_DARK, t));   // darker = costlier
        } else {
            addDashedLine(roads, a, b, width, BLOCKED_COLOR, 14.f, 10.f);
        }
    }
    window.draw(glow);
    window.draw(roads);
}

// a fading line along the route of a fresh REROUTE or ASSIGN
void MapView::drawRouteEffects(sf::RenderWindow& window, const Session& s, const Effects& fx) {
    sf::VertexArray lines(sf::PrimitiveType::Triangles);
    for (int i = 0; i < fx.list.size(); i++) {
        const Effect& e = fx.list[i];
        if (e.kind != FX_REROUTE && e.kind != FX_ASSIGN) {
            continue;
        }
        float strength = 1.f - e.age / e.life;
        sf::Color color = REROUTE_COLOR;
        float width = 16.f;
        if (e.kind == FX_ASSIGN) {
            color = capabilityColor(s.world().robots[e.index].capability);
            width = 9.f;
        }
        for (int j = 0; j + 1 < e.path.size(); j++) {
            addThickLine(lines, s.layout.pos[e.path[j]], s.layout.pos[e.path[j + 1]], width,
                         withAlpha(color, strength * 0.85f));
        }
    }
    window.draw(lines);
}

// the selected robot's real remaining route: current road, then the route queue
void MapView::drawPlannedRoute(sf::RenderWindow& window, const Session& s, int ri) {
    const World& w = s.world();
    const Robot& r = w.robots[ri];
    sf::Color color = withAlpha(capabilityColor(r.capability), 0.85f);
    sf::VertexArray lines(sf::PrimitiveType::Triangles);

    sf::Vector2f from = robotPos(s, ri);
    int cur = r.location;
    if (r.onConn != NO_INDEX) {
        cur = w.env.connections[r.onConn].other(r.location);
        addThickLine(lines, from, s.layout.pos[cur], 10.f, color);
        from = s.layout.pos[cur];
    }
    const LinkedList<int>::Node* p = r.route.first();
    while (p != nullptr) {
        int next = w.env.connections[p->value].other(cur);
        addThickLine(lines, s.layout.pos[cur], s.layout.pos[next], 10.f, color);
        addSquare(lines, s.layout.pos[cur], 12.f, color);
        cur = next;
        p = p->next;
    }
    window.draw(lines);
    if (r.targetLocation != NO_INDEX) {
        drawRing(window, s.layout.pos[r.targetLocation], NODE_SIZE * 0.85f, 4.f, ACCENT);
    }
}

void MapView::drawLocations(sf::RenderWindow& window, const Session& s, const Assets& assets, const Effects& fx,
                            Selection sel, Selection hover) {
    const Environment& env = s.world().env;
    sf::VertexArray squares(sf::PrimitiveType::Triangles);
    for (int i = 0; i < env.locationCount(); i++) {
        sf::Vector2f p = s.layout.pos[i];
        if (!onScreen(p, NODE_SIZE)) {
            continue;
        }
        const Location& place = env.locations[i];
        bool junction = place.type == LocationType::JUNCTION;
        bool down = place.type == LocationType::CHARGING && !place.stationOpen;
        float size = NODE_SIZE;
        if (junction) {
            size = JUNCTION_SIZE;
        }
        sf::Color tint = sf::Color::White;
        if (down) {
            tint = OFFLINE_TINT;        // a closed charger greys out
        }

        if (detailed) {
            drawIcon(window, assets.location[(int)place.type], p, size, tint);
            if (down) {
                drawIcon(window, assets.icon[ICON_POWER], p + sf::Vector2f(size * 0.45f, -size * 0.45f), 14.f, BAD_COLOR);
            }
        } else {
            sf::Color c = locationColor(place.type);
            if (down) {
                c = OFFLINE_TINT;
            }
            float dot = size;
            if (dot * ppu < 3.f) {
                dot = 3.f / ppu;
            }
            addSquare(squares, p, dot, c);
        }

        float wentDown = fx.strength(FX_STATION_DOWN, i);
        float cameUp = fx.strength(FX_STATION_UP, i);
        if (wentDown > 0.f) {
            drawRing(window, p, NODE_SIZE * (0.6f + (1.f - wentDown) * 1.4f), 4.f / ppu + 2.f, withAlpha(BAD_COLOR, wentDown));
        }
        if (cameUp > 0.f) {
            drawRing(window, p, NODE_SIZE * (0.6f + (1.f - cameUp) * 1.4f), 4.f / ppu + 2.f, withAlpha(GOOD_COLOR, cameUp));
        }
        if (sel.kind == SEL_LOCATION && sel.index == i) {
            drawRing(window, p, size * 0.8f, 3.f, ACCENT);
        } else if (hover.kind == SEL_LOCATION && hover.index == i) {
            drawRing(window, p, size * 0.8f, 2.f, withAlpha(TEXT_COLOR, 0.7f));
        }
    }
    window.draw(squares);
}

void MapView::drawRequests(sf::RenderWindow& window, const Session& s, const Assets& assets, const Effects& fx,
                           Selection sel, Selection hover) {
    const World& w = s.world();

    // first the lines from assigned requests to their robots
    sf::VertexArray links(sf::PrimitiveType::Triangles);
    for (int i = 0; i < w.requests.size(); i++) {
        const Request& q = w.requests[i];
        if (reqShown[i] && q.assignedRobot != NO_INDEX) {
            sf::Color c = withAlpha(capabilityColor(w.robots[q.assignedRobot].capability), 0.7f);
            addDashedLine(links, reqPos[i], robotPos(s, q.assignedRobot), 3.f, c, 8.f, 6.f);
        }
    }
    window.draw(links);

    sf::VertexArray squares(sf::PrimitiveType::Triangles);
    for (int i = 0; i < w.requests.size(); i++) {
        if (!reqShown[i] || !onScreen(reqPos[i], REQUEST_SIZE * 3.f)) {
            continue;
        }
        const Request& q = w.requests[i];
        sf::Vector2f p = reqPos[i];
        float size = REQUEST_SIZE;
        float alpha = 1.f;
        if (q.state == RequestState::PENDING) {
            size *= 1.f + 0.14f * std::sin(clock * 5.f);    // waiting requests pulse
        }
        float grow = fx.strength(FX_URGENCY, i);
        size *= 1.f + 1.0f * grow;                          // SET_URGENCY: the marker grows
        if (q.state == RequestState::COMPLETED) {
            alpha = fx.strength(FX_COMPLETE, i);            // completed: fade out
        }
        if (q.state == RequestState::FAILED) {
            alpha = fx.strength(FX_FAIL, i);                // failed: fade out
        }

        if (!detailed) {
            float dot = size;
            if (dot * ppu < 3.f) {
                dot = 3.f / ppu;
            }
            addSquare(squares, p, dot, withAlpha(urgencyColor(q.urgency), alpha));
            continue;
        }
        drawIcon(window, assets.request, p, size, withAlpha(urgencyColor(q.urgency), alpha));
        if (grow > 0.f) {
            drawRing(window, p, size * 0.8f, 3.f, withAlpha(urgencyColor(q.urgency), grow));
        }
        if (q.state == RequestState::COMPLETED) {
            drawIcon(window, assets.icon[ICON_CHECK], p, 16.f, withAlpha(GOOD_COLOR, alpha));
        }
        if (q.state == RequestState::FAILED) {
            drawIcon(window, assets.icon[ICON_CROSS], p, 16.f, withAlpha(BAD_COLOR, alpha));
        }
        if (q.state == RequestState::IN_PROGRESS) {
            // work done so far, from remainingWork / duration
            float done = 1.f - (float)q.remainingWork / q.duration;
            sf::RectangleShape back({24.f, 4.f});
            back.setPosition(p + sf::Vector2f(-12.f, size * 0.55f));
            back.setFillColor(sf::Color(20, 20, 30));
            window.draw(back);
            sf::RectangleShape bar({24.f * done, 4.f});
            bar.setPosition(back.getPosition());
            bar.setFillColor(ACCENT);
            window.draw(bar);
        }
        if (sel.kind == SEL_REQUEST && sel.index == i) {
            drawRing(window, p, size * 0.75f, 3.f, ACCENT);
        } else if (hover.kind == SEL_REQUEST && hover.index == i) {
            drawRing(window, p, size * 0.75f, 2.f, withAlpha(TEXT_COLOR, 0.7f));
        }
    }
    window.draw(squares);
}

void MapView::drawRobots(sf::RenderWindow& window, const Session& s, const Assets& assets, const Effects& fx,
                         Selection sel, Selection hover) {
    const World& w = s.world();
    sf::VertexArray squares(sf::PrimitiveType::Triangles);
    float pulse = 0.5f + 0.5f * std::sin(clock * 10.f);

    for (int k = 0; k < w.robotsById.size(); k++) {
        int ri = w.robotsById[k];
        const Robot& r = w.robots[ri];
        sf::Vector2f p = robotPos(s, ri);
        if (!onScreen(p, ROBOT_SIZE * 2.f)) {
            continue;
        }
        bool offline = r.state == RobotState::OFFLINE;

        float rerouted = fx.strength(FX_REROUTE, ri);
        if (rerouted > 0.f) {
            drawRing(window, p, ROBOT_SIZE * (0.7f + 0.2f * pulse), 4.f, withAlpha(REROUTE_COLOR, rerouted));
        }
        float off = fx.strength(FX_ROBOT_OFF, ri);
        float on = fx.strength(FX_ROBOT_ON, ri);
        if (off > 0.f) {
            drawRing(window, p, ROBOT_SIZE * (0.6f + (1.f - off)), 4.f, withAlpha(BAD_COLOR, off));
        }
        if (on > 0.f) {
            drawRing(window, p, ROBOT_SIZE * (0.6f + (1.f - on)), 4.f, withAlpha(GOOD_COLOR, on));
        }

        if (!detailed) {
            float dot = ROBOT_SIZE * 0.8f;
            if (dot * ppu < 4.f) {
                dot = 4.f / ppu;
            }
            sf::Color c = capabilityColor(r.capability);
            if (offline) {
                c = OFFLINE_TINT;
            }
            addSquare(squares, p, dot, c);
            continue;
        }

        sf::Color tint = sf::Color::White;
        if (offline) {
            tint = OFFLINE_TINT;
        }
        drawIcon(window, assets.robot[(int)r.capability], p, ROBOT_SIZE, tint);
        if (offline) {
            drawIcon(window, assets.icon[ICON_ZZ], p + sf::Vector2f(12.f, -16.f), 12.f, TEXT_COLOR);
        }

        // battery bar under the robot
        float level = (float)r.battery / r.maxBattery;
        sf::Color batteryColor = GOOD_COLOR;
        if (r.battery * 100 < w.params.lowBatteryPercent * r.maxBattery) {
            batteryColor = BAD_COLOR;
        } else if (level < 0.6f) {
            batteryColor = ACCENT;
        }
        sf::RectangleShape back({26.f, 5.f});
        back.setPosition(p + sf::Vector2f(-13.f, ROBOT_SIZE * 0.55f));
        back.setFillColor(sf::Color(20, 20, 30));
        back.setOutlineThickness(1.f);
        back.setOutlineColor(sf::Color(20, 20, 30));
        window.draw(back);
        sf::RectangleShape bar({26.f * level, 5.f});
        bar.setPosition(back.getPosition());
        bar.setFillColor(batteryColor);
        window.draw(bar);

        if (sel.kind == SEL_ROBOT && sel.index == ri) {
            drawRing(window, p, ROBOT_SIZE * 0.75f, 3.f, ACCENT);
        } else if (hover.kind == SEL_ROBOT && hover.index == ri) {
            drawRing(window, p, ROBOT_SIZE * 0.75f, 2.f, withAlpha(TEXT_COLOR, 0.7f));
        }
    }
    window.draw(squares);
}

// ------------------------------------------------------------ labels (screen pixels)

void MapView::drawLabels(sf::RenderWindow& window, const Session& s, const Assets& assets, const Camera& cam) {
    const World& w = s.world();

    // location IDs once the icons are big enough to read
    if (NODE_SIZE * ppu >= 26.f) {
        for (int i = 0; i < w.env.locationCount(); i++) {
            if (!onScreen(s.layout.pos[i], NODE_SIZE)) {
                continue;
            }
            sf::Vector2i px = window.mapCoordsToPixel(s.layout.pos[i], cam.view);
            Str id = to_string(w.env.locations[i].id);
            float half = NODE_SIZE * ppu / 2.f;
            if (w.env.locations[i].type == LocationType::JUNCTION) {
                half = JUNCTION_SIZE * ppu / 2.f;
            }
            float tw = textWidth(assets.mono, id, 18);
            drawText(window, assets.mono, id, px.x - tw / 2.f, px.y + half - 2.f, 18, TEXT_COLOR);
        }
    }
    // road costs when zoomed in further
    if (ppu >= 1.3f) {
        for (int c = 0; c < w.env.connectionCount(); c++) {
            const Connection& road = w.env.connections[c];
            sf::Vector2f mid = (s.layout.pos[road.a] + s.layout.pos[road.b]) / 2.f + s.layout.laneShift(w.env, c);
            if (!onScreen(mid, 0.f)) {
                continue;
            }
            sf::Vector2i px = window.mapCoordsToPixel(mid, cam.view);
            Str cost = to_string(road.cost);
            sf::RectangleShape chip({textWidth(assets.mono, cost, 16) + 6.f, 14.f});
            chip.setPosition({(float)px.x - 3.f, (float)px.y - 7.f});
            chip.setFillColor(sf::Color(26, 29, 42, 210));
            window.draw(chip);
            drawText(window, assets.mono, cost, (float)px.x, (float)px.y - 10.f, 16, DIM_TEXT);
        }
    }
    // robot ID and state letter (A, T, W, R, C, X) next to each robot
    if (ROBOT_SIZE * ppu >= 18.f) {
        for (int k = 0; k < w.robotsById.size(); k++) {
            int ri = w.robotsById[k];
            const Robot& r = w.robots[ri];
            sf::Vector2f p = robotPos(s, ri);
            if (!onScreen(p, ROBOT_SIZE)) {
                continue;
            }
            sf::Vector2i px = window.mapCoordsToPixel(p, cam.view);
            float half = ROBOT_SIZE * ppu / 2.f;
            Str badge = to_string(r.id) + stateLetter(r.state);
            float tw = textWidth(assets.mono, badge, 16);
            sf::RectangleShape chip({tw + 6.f, 14.f});
            chip.setPosition({px.x + half - 4.f, px.y - half - 6.f});
            chip.setFillColor(stateColor(r.state));
            window.draw(chip);
            drawText(window, assets.mono, badge, px.x + half - 1.f, px.y - half - 10.f, 16, sf::Color(24, 24, 36));
        }
    }
}

// ------------------------------------------------------------ picking

Selection MapView::pick(const Session& s, sf::Vector2f point) const {
    const World& w = s.world();
    Selection best;
    if (curSlot.size() != w.robots.size() || reqShown.size() != w.requests.size()) {
        return best;                    // not drawn yet for this world (first frame, new file)
    }
    float bestDist = 0.f;
    float extra = 6.f / ppu;            // a few pixels of slack when zoomed out

    for (int i = 0; i < w.robots.size(); i++) {
        float d = length(robotPos(s, i) - point);
        if (d < ROBOT_SIZE * 0.6f + extra && (best.kind == SEL_NONE || d < bestDist)) {
            best.kind = SEL_ROBOT;
            best.index = i;
            bestDist = d;
        }
    }
    if (best.kind != SEL_NONE) {
        return best;
    }
    for (int i = 0; i < reqShown.size(); i++) {
        if (!reqShown[i]) {
            continue;
        }
        float d = length(reqPos[i] - point);
        if (d < REQUEST_SIZE * 0.6f + extra && (best.kind == SEL_NONE || d < bestDist)) {
            best.kind = SEL_REQUEST;
            best.index = i;
            bestDist = d;
        }
    }
    if (best.kind != SEL_NONE) {
        return best;
    }
    for (int i = 0; i < w.env.locationCount(); i++) {
        float d = length(s.layout.pos[i] - point);
        if (d < NODE_SIZE * 0.6f + extra && (best.kind == SEL_NONE || d < bestDist)) {
            best.kind = SEL_LOCATION;
            best.index = i;
            bestDist = d;
        }
    }
    return best;
}
