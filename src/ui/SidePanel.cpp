// File:    src/ui/SidePanel.cpp
// Owner:   Rabia (GUI)
// Purpose: Statistics, selection details and the scrolling log.
#include "SidePanel.h"
#include "Theme.h"
#include "UiDraw.h"

const float ROW = 20.f;

Str oneDecimal(double v) {
    int tenths = (int)(v * 10.0 + 0.5);
    return to_string(tenths / 10) + "." + to_string(tenths % 10);
}

static void row(sf::RenderWindow& window, const Assets& assets, float x, float y,
                const Str& label, const Str& value, sf::Color valueColor) {
    drawText(window, assets.mono, label, x, y, 20, DIM_TEXT);
    drawText(window, assets.mono, value, x + 104.f, y, 20, valueColor);
}

static float heading(sf::RenderWindow& window, const Assets& assets, float x, float y, const Str& text) {
    drawText(window, assets.title, text, x, y, 18, ACCENT);
    return y + 28.f;
}

void SidePanel::scrollBy(int lines) {
    scroll += lines;
    if (scroll < 0) {
        scroll = 0;
    }
}

void SidePanel::draw(sf::RenderWindow& window, sf::FloatRect area, const Assets& assets, const Session& s, Selection sel) {
    sf::RectangleShape back(area.size);
    back.setPosition(area.position);
    back.setFillColor(PANEL_COLOR);
    window.draw(back);
    sf::RectangleShape edge({2.f, area.size.y});
    edge.setPosition(area.position);
    edge.setFillColor(PANEL_EDGE);
    window.draw(edge);
    if (!s.isLoaded()) {
        return;
    }
    float x = area.position.x + 16.f;
    float y = area.position.y + 12.f;
    y = drawStats(window, x, y, area.size.x - 32.f, assets, s);
    y = drawSelection(window, x, y + 6.f, assets, s, sel);
    sf::FloatRect logBox({x - 6.f, y + 6.f}, {area.size.x - 20.f, area.position.y + area.size.y - y - 16.f});
    drawLog(window, logBox, assets, s);
}

float SidePanel::drawStats(sf::RenderWindow& window, float x, float y, float width, const Assets& assets, const Session& s) {
    const World& w = s.world();
    const Simulation& sim = s.sim();

    // counted straight from the World, the same way Statistics::finalize does it
    int completed = 0;
    int failed = 0;
    int pending = 0;
    int active = 0;
    int responseSum = 0;
    int maxResponse = 0;
    for (int i = 0; i < w.requests.size(); i++) {
        const Request& q = w.requests[i];
        if (!q.reported) {
            continue;
        }
        if (q.state == RequestState::COMPLETED) {
            completed++;
            responseSum += q.responseTime();
            if (q.responseTime() > maxResponse) {
                maxResponse = q.responseTime();
            }
        } else if (q.state == RequestState::FAILED) {
            failed++;
        } else if (q.state == RequestState::PENDING) {
            pending++;
        } else {
            active++;
        }
    }
    int distance = 0;
    int batteryUsed = 0;
    int busy = 0;
    for (int i = 0; i < w.robots.size(); i++) {
        distance += w.robots[i].distanceTravelled;
        batteryUsed += w.robots[i].batteryUsed;
        if (w.robots[i].state != RobotState::AVAILABLE && w.robots[i].state != RobotState::OFFLINE) {
            busy++;
        }
    }
    double avg = 0.0;
    if (completed > 0) {
        avg = (double)responseSum / completed;
    }

    Str title = "STATISTICS";
    if (s.isFinished()) {
        title = "STATISTICS (final)";
    }
    y = heading(window, assets, x, y, title);
    float col = width / 2.f;
    row(window, assets, x, y, "completed", to_string(completed), GOOD_COLOR);
    row(window, assets, x + col, y, "failed", to_string(failed), BAD_COLOR);
    y += ROW;
    row(window, assets, x, y, "pending", to_string(pending), ACCENT);
    row(window, assets, x + col, y, "assigned", to_string(active), sf::Color(124, 236, 244));
    y += ROW;
    row(window, assets, x, y, "not yet", to_string(w.requests.size() - w.nextRequest), DIM_TEXT);
    row(window, assets, x + col, y, "robots busy", to_string(busy) + "/" + to_string(w.robots.size()), TEXT_COLOR);
    y += ROW;
    row(window, assets, x, y, "avg resp", oneDecimal(avg), TEXT_COLOR);
    row(window, assets, x + col, y, "max resp", to_string(maxResponse), TEXT_COLOR);
    y += ROW;
    row(window, assets, x, y, "reroutes", to_string(sim.rerouteCount()), REROUTE_COLOR);
    row(window, assets, x + col, y, "conflicts", to_string(sim.conflictCount()), TEXT_COLOR);
    y += ROW;
    row(window, assets, x, y, "batt. rej.", to_string(sim.batteryRejectionCount()), TEXT_COLOR);
    row(window, assets, x + col, y, "reassigned", to_string(sim.reassignmentCount()), TEXT_COLOR);
    y += ROW;
    row(window, assets, x, y, "distance", to_string(distance), TEXT_COLOR);
    row(window, assets, x + col, y, "battery used", to_string(batteryUsed), TEXT_COLOR);
    y += ROW;
    row(window, assets, x, y, "dijkstra", to_string(sim.dijkstraRuns()), DIM_TEXT);
    row(window, assets, x + col, y, "net version", to_string(w.networkVersion()), DIM_TEXT);
    return y + ROW + 6.f;
}

// the route of a robot as location IDs: next location, then the rest of the queue
static Str routeText(const World& w, const Robot& r) {
    int cur = r.location;
    Str text = "";
    if (r.onConn != NO_INDEX) {
        cur = w.env.connections[r.onConn].other(r.location);
        text = to_string(w.env.locations[cur].id);
    }
    const LinkedList<int>::Node* p = r.route.first();
    while (p != nullptr) {
        if (text == "") {
            text = to_string(w.env.locations[cur].id);
        }
        cur = w.env.connections[p->value].other(cur);
        text += "-" + to_string(w.env.locations[cur].id);
        p = p->next;
    }
    if (text == "") {
        return "-";
    }
    return text;
}

float SidePanel::drawSelection(sf::RenderWindow& window, float x, float y, const Assets& assets, const Session& s, Selection sel) {
    const World& w = s.world();
    y = heading(window, assets, x, y, "SELECTED");
    if (sel.kind == SEL_NONE) {
        drawText(window, assets.mono, "click a robot, request or location", x, y, 20, DIM_TEXT);
        return y + ROW * 2.f;
    }

    if (sel.kind == SEL_ROBOT) {
        const Robot& r = w.robots[sel.index];
        drawIcon(window, assets.robot[(int)r.capability], {x + 14.f, y + 14.f}, 28.f, sf::Color::White);
        drawText(window, assets.title, "Robot " + to_string(r.id) + "  " + toString(r.capability), x + 36.f, y + 2.f, 18,
                 capabilityColor(r.capability));
        y += 34.f;
        row(window, assets, x, y, "state", toString(r.state), stateColor(r.state));
        y += ROW;
        int percent = r.battery * 100 / r.maxBattery;
        row(window, assets, x, y, "battery", to_string(r.battery) + " / " + to_string(r.maxBattery)
            + "  (" + to_string(percent) + "%)", TEXT_COLOR);
        y += ROW;
        Str where = "at location " + to_string(w.env.locations[r.location].id);
        if (r.onConn != NO_INDEX) {
            const Connection& road = w.env.connections[r.onConn];
            where = "road " + to_string(road.id) + ": " + to_string(w.env.locations[r.location].id) + "->"
                  + to_string(w.env.locations[road.other(r.location)].id) + "  " + to_string(r.progress)
                  + "/" + to_string(road.cost);
        }
        row(window, assets, x, y, "position", where, TEXT_COLOR);
        y += ROW;
        Str job = "-";
        if (r.assignedRequest != NO_INDEX) {
            job = "request " + to_string(w.requests[r.assignedRequest].id);
        }
        row(window, assets, x, y, "job", job, TEXT_COLOR);
        y += ROW;
        row(window, assets, x, y, "route", routeText(w, r), capabilityColor(r.capability));
        y += ROW;
        row(window, assets, x, y, "travelled", to_string(r.distanceTravelled) + "  (used "
            + to_string(r.batteryUsed) + " battery)", DIM_TEXT);
        return y + ROW;
    }

    if (sel.kind == SEL_REQUEST) {
        const Request& q = w.requests[sel.index];
        drawIcon(window, assets.request, {x + 12.f, y + 12.f}, 24.f, urgencyColor(q.urgency));
        drawText(window, assets.title, "Request " + to_string(q.id) + "  " + toString(q.category), x + 32.f, y + 2.f, 18,
                 urgencyColor(q.urgency));
        y += 34.f;
        row(window, assets, x, y, "state", toString(q.state), TEXT_COLOR);
        y += ROW;
        row(window, assets, x, y, "urgency", to_string(q.urgency) + "  (reported t=" + to_string(q.reportTime) + ")", urgencyColor(q.urgency));
        y += ROW;
        row(window, assets, x, y, "location", to_string(w.env.locations[q.location].id) + "  "
            + w.env.locations[q.location].name, TEXT_COLOR);
        y += ROW;
        row(window, assets, x, y, "work", to_string(q.remainingWork) + " of " + to_string(q.duration) + " steps left", TEXT_COLOR);
        y += ROW;
        Str robot = "-";
        if (q.assignedRobot != NO_INDEX) {
            robot = "robot " + to_string(w.robots[q.assignedRobot].id);
        }
        row(window, assets, x, y, "robot", robot, TEXT_COLOR);
        y += ROW;
        Str note = "";
        if (q.state == RequestState::COMPLETED) {
            note = "response " + to_string(q.responseTime()) + " (done t=" + to_string(q.completionTime) + ")";
        } else if (q.state == RequestState::FAILED) {
            note = "failed: " + toString(q.failReason);
        } else if (q.unreachable) {
            note = "unreachable: waits for an UNBLOCK";
        }
        row(window, assets, x, y, "note", note, DIM_TEXT);
        return y + ROW;
    }

    const Location& place = w.env.locations[sel.index];
    drawIcon(window, assets.location[(int)place.type], {x + 12.f, y + 12.f}, 24.f, sf::Color::White);
    drawText(window, assets.title, "Location " + to_string(place.id), x + 32.f, y + 2.f, 18, locationColor(place.type));
    y += 34.f;
    row(window, assets, x, y, "name", place.name, TEXT_COLOR);
    y += ROW;
    Str type = toString(place.type);
    if (place.type == LocationType::CHARGING) {
        if (place.stationOpen) {
            type += "  (station UP)";
        } else {
            type += "  (station DOWN)";
        }
    }
    row(window, assets, x, y, "type", type, TEXT_COLOR);
    y += ROW;
    int roads = 0;
    int open = 0;
    const LinkedList<AdjEntry>::Node* p = w.env.neighbours(sel.index).first();
    while (p != nullptr) {
        roads++;
        if (w.env.isOpen(p->value.conn)) {
            open++;
        }
        p = p->next;
    }
    row(window, assets, x, y, "roads", to_string(roads) + "  (" + to_string(open) + " open)", TEXT_COLOR);
    y += ROW;
    int waiting = 0;
    for (int i = 0; i < w.requests.size(); i++) {
        if (w.requests[i].location == sel.index && w.requests[i].reported && !w.requests[i].isFinished()) {
            waiting++;
        }
    }
    row(window, assets, x, y, "requests", to_string(waiting) + " open here", TEXT_COLOR);
    return y + ROW;
}

void SidePanel::drawLog(sf::RenderWindow& window, sf::FloatRect box, const Assets& assets, const Session& s) {
    drawBox(window, box, sf::Color(16, 18, 28), PANEL_EDGE);
    float x = box.position.x + 10.f;
    drawText(window, assets.title, "LOG", x, box.position.y + 8.f, 18, ACCENT);
    drawText(window, assets.mono, "(wheel to scroll)", x + 50.f, box.position.y + 8.f, 18, DIM_TEXT);

    float top = box.position.y + 36.f;
    int rows = (int)((box.position.y + box.size.y - top - 8.f) / 18.f);
    int count = s.logCount();
    if (scroll > count - rows) {
        scroll = count - rows;
    }
    if (scroll < 0) {
        scroll = 0;
    }
    int first = count - rows - scroll;
    if (first < 0) {
        first = 0;
    }
    // VT323 is monospaced: every character has the same width
    int maxChars = (int)((box.size.x - 22.f) / textWidth(assets.mono, "M", 18));
    for (int i = 0; i < rows && first + i < count; i++) {
        Str line = s.logLine(first + i);
        if ((int)line.size() > maxChars && maxChars > 2) {
            line = line.substr(0, maxChars - 2) + "..";     // keep it inside the panel
        }
        drawText(window, assets.mono, line, x, top + i * 18.f - 4.f, 18, logColor(" " + s.logLine(first + i)));
    }
}
