// File:    src/core/ScenarioLoader.cpp
// Owner:   Rabia
// Purpose: Reading and checking scenario files.
#include "ScenarioLoader.h"
#include "../containers/MergeSort.h"
#include <iostream>

// which section the records we are reading belong to
const int SEC_NONE = 0;
const int SEC_LOCATIONS = 1;
const int SEC_CONNECTIONS = 2;
const int SEC_ROBOTS = 3;
const int SEC_REQUESTS = 4;
const int SEC_EVENTS = 5;
const int SEC_SKIP = 6;     // bad or unknown header: ignore its records

// every file should have these; a missing one gets its default and a warning
const int SPEC_PARAM_COUNT = 5;
const char* const SPEC_PARAMS[SPEC_PARAM_COUNT] = {
    "max_steps", "speed", "battery_per_cost_unit", "battery_per_work_step", "recharge_per_step"
};

static bool earlierRequest(const Request& a, const Request& b) { return a.reportTime < b.reportTime; }
static bool earlierEvent(const Event& a, const Event& b)       { return a.time < b.time; }
static bool smallerInt(const int& a, const int& b)             { return a < b; }

static bool isSpace(char ch) {
    return ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n';   // '\r' from Windows line ends
}

static bool isLetter(char ch) {
    return (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z');
}

static bool isSectionWord(const Str& word) {
    return word == "LOCATIONS" || word == "CONNECTIONS" || word == "ROBOTS"
        || word == "REQUESTS" || word == "EVENTS";
}

static void clearWorld(World& world) {
    world.scenarioName = "";
    world.params = Params();
    world.env.clear();
    world.robots.clear();
    world.robotsById.clear();
    world.requests.clear();
    world.events.clear();
    world.locIndex.init(0);
    world.connIndex.init(0);
    world.robotIndex.init(0);
    world.requestIndex.init(0);
    world.currentTime = 0;
    world.nextRequest = 0;
    world.nextEvent = 0;
    world.networkChangedThisStep = false;
}

bool ScenarioLoader::load(const Str& path, World& world) {
    errors.clear();
    warnings.clear();
    clearWorld(world);

    ifstream file(path);
    if (!file.is_open()) {
        addError(0, "cannot open file " + path);
        return false;
    }
    readFile(file, world);
    validateReferences(world);
    sortAndIndex(world);
    return errors.size() == 0;
}

void ScenarioLoader::readFile(ifstream& file, World& world) {
    Str tokens[MAX_TOKENS];
    Str line;
    int lineNo = 0;
    int section = SEC_NONE;
    Str sectionName;
    int expected = 0;       // count written in the section header
    int got = 0;            // records read so far in this section
    int headerLine = 0;
    bool sawEnd = false;
    bool seenParam[SPEC_PARAM_COUNT] = {false, false, false, false, false};

    while (getline(file, line)) {
        lineNo++;
        int n = tokenize(line, tokens, MAX_TOKENS);
        if (n == 0 || tokens[0][0] == '#') {
            continue;   // blank line or comment
        }

        // records start with a number, keywords with a letter
        if (!isLetter(tokens[0][0])) {
            if (section == SEC_NONE) {
                addError(lineNo, "record outside any section");
            } else if (section != SEC_SKIP) {
                got++;
                parseRecord(section, lineNo, tokens, n, world);
            }
            continue;
        }

        // a keyword ends the section before it
        checkCount(section, sectionName, headerLine, expected, got);
        section = SEC_NONE;

        Str word = tokens[0];
        if (word == "END") {
            sawEnd = true;
            break;
        } else if (word == "SCENARIO") {
            if (n != 2) {
                addError(lineNo, "SCENARIO needs exactly one name");
            } else {
                world.scenarioName = tokens[1];
            }
        } else if (word == "PARAM") {
            for (int i = 0; i < SPEC_PARAM_COUNT; i++) {
                if (n >= 2 && tokens[1] == SPEC_PARAMS[i]) {
                    seenParam[i] = true;
                }
            }
            parseParam(lineNo, tokens, n, world);
        } else if (isSectionWord(word)) {
            section = startSection(lineNo, tokens, n, world, expected);
            sectionName = word;
            got = 0;
            headerLine = lineNo;
        } else {
            addError(lineNo, "unknown section keyword " + word);
            section = SEC_SKIP;
        }
    }

    checkCount(section, sectionName, headerLine, expected, got);   // file ended inside a section
    if (!sawEnd) {
        addError(0, "file ends without the END line");
    }
    warnMissingParams(seenParam, world.params);
}

// "KEYWORD count": check the count and make room. Returns the section code.
int ScenarioLoader::startSection(int lineNo, Str tokens[], int n, World& world, int& count) {
    Str word = tokens[0];
    if (n != 2 || !parseInt(tokens[1], count) || count < 0) {
        addError(lineNo, "section header " + word + " needs one count (a whole number >= 0)");
        return SEC_SKIP;
    }
    // each map is set up once, so a repeated section keeps the IDs it already has
    if (word == "LOCATIONS") {
        world.env.locations.reserve(count);
        if (world.locIndex.size() == 0) {
            world.locIndex.init(count);
        }
        return SEC_LOCATIONS;
    }
    if (word == "CONNECTIONS") {
        world.env.connections.reserve(count);
        if (world.connIndex.size() == 0) {
            world.connIndex.init(count);
        }
        return SEC_CONNECTIONS;
    }
    if (word == "ROBOTS") {
        world.robots.reserve(count);
        if (world.robotIndex.size() == 0) {
            world.robotIndex.init(count);
        }
        return SEC_ROBOTS;
    }
    if (word == "REQUESTS") {
        world.requests.reserve(count);
        if (world.requestIndex.size() == 0) {
            world.requestIndex.init(count);
        }
        return SEC_REQUESTS;
    }
    world.events.reserve(count);
    return SEC_EVENTS;
}

void ScenarioLoader::parseRecord(int section, int lineNo, Str tokens[], int n, World& world) {
    if (section == SEC_LOCATIONS) {
        parseLocation(lineNo, tokens, n, world);
    } else if (section == SEC_CONNECTIONS) {
        parseConnection(lineNo, tokens, n, world);
    } else if (section == SEC_ROBOTS) {
        parseRobot(lineNo, tokens, n, world);
    } else if (section == SEC_REQUESTS) {
        parseRequest(lineNo, tokens, n, world);
    } else {
        parseEvent(lineNo, tokens, n, world);
    }
}

void ScenarioLoader::checkCount(int section, const Str& name, int headerLine, int expected, int got) {
    if (section == SEC_NONE || section == SEC_SKIP || got == expected) {
        return;
    }
    addError(headerLine, name + " count is " + to_string(expected) + " but "
             + to_string(got) + " records follow");
}

void ScenarioLoader::warnMissingParams(const bool seen[], const Params& p) {
    int defaults[SPEC_PARAM_COUNT] = {
        p.maxSteps, p.speed, p.batteryPerCostUnit, p.batteryPerWorkStep, p.rechargePerStep
    };
    for (int i = 0; i < SPEC_PARAM_COUNT; i++) {
        if (!seen[i]) {
            addWarning(0, "PARAM " + Str(SPEC_PARAMS[i]) + " missing, using default " + to_string(defaults[i]));
        }
    }
}

void ScenarioLoader::printMessages(ostream& out) const {
    for (int i = 0; i < errors.size(); i++) {
        out << "error: line " << errors[i].line << ": " << errors[i].text << "\n";
    }
    for (int i = 0; i < warnings.size(); i++) {
        out << "warning: line " << warnings[i].line << ": " << warnings[i].text << "\n";
    }
}

int ScenarioLoader::tokenize(const Str& line, Str tokens[], int maxTokens) {
    int n = 0;
    int i = 0;
    int len = (int)line.size();
    while (i < len && n < maxTokens) {
        while (i < len && isSpace(line[i])) {
            i++;
        }
        if (i >= len) {
            break;
        }
        int start = i;
        while (i < len && !isSpace(line[i])) {
            i++;
        }
        tokens[n] = line.substr(start, i - start);
        n++;
    }
    return n;
}

bool ScenarioLoader::parseInt(const Str& s, int& out) {
    int len = (int)s.size();
    int i = 0;
    bool negative = false;
    if (len > 0 && s[0] == '-') {
        negative = true;
        i = 1;
    }
    if (i >= len) {
        return false;   // "" or just "-"
    }
    long long value = 0;
    while (i < len) {
        if (s[i] < '0' || s[i] > '9') {
            return false;
        }
        value = value * 10 + (s[i] - '0');
        if (value > 2147483648LL) {
            return false;   // too big even for -2147483648
        }
        i++;
    }
    if (negative) {
        value = -value;
    }
    if (value > 2147483647LL) {
        return false;
    }
    out = (int)value;
    return true;
}

void ScenarioLoader::addError(int lineNo, const Str& text) {
    LoadMessage m;
    m.line = lineNo;
    m.text = text;
    errors.push_back(m);
}

void ScenarioLoader::addWarning(int lineNo, const Str& text) {
    LoadMessage m;
    m.line = lineNo;
    m.text = text;
    warnings.push_back(m);
}

void ScenarioLoader::parseParam(int lineNo, Str tokens[], int n, World& world) {
    if (n != 3) {
        addError(lineNo, "PARAM needs a key and one value");
        return;
    }
    Str key = tokens[1];
    Params& p = world.params;
    int* target = nullptr;
    int minValue = 0;
    if (key == "max_steps") {
        target = &p.maxSteps;
    } else if (key == "speed") {
        target = &p.speed;
        minValue = 1;
    } else if (key == "battery_per_cost_unit") {
        target = &p.batteryPerCostUnit;
    } else if (key == "battery_per_work_step") {
        target = &p.batteryPerWorkStep;
    } else if (key == "recharge_per_step") {
        target = &p.rechargePerStep;
        minValue = 1;
    } else if (key == "aging_interval") {
        target = &p.agingInterval;
        minValue = 1;
    } else if (key == "low_battery_percent") {
        target = &p.lowBatteryPercent;
    } else {
        addWarning(lineNo, "unknown PARAM key " + key + " (ignored)");
        return;
    }

    int value = 0;
    if (!parseInt(tokens[2], value)) {
        addError(lineNo, "PARAM " + key + " value '" + tokens[2] + "' is not a whole number");
        return;
    }
    if (value < minValue || (key == "low_battery_percent" && value > 100)) {
        addError(lineNo, "PARAM " + key + " value " + tokens[2] + " is out of range");
        return;
    }
    *target = value;
}

void ScenarioLoader::parseLocation(int lineNo, Str tokens[], int n, World& world) {
    if (n != 3) {
        addError(lineNo, "location needs 3 fields (id name type), found " + to_string(n));
    }
    int id = 0;
    if (!parseInt(tokens[0], id)) {
        addError(lineNo, "location ID '" + tokens[0] + "' is not a number");
        return;
    }
    LocationType type = LocationType::JUNCTION;
    if (n >= 3 && !fromString(tokens[2], type)) {
        addError(lineNo, "location " + tokens[0] + " has unknown type " + tokens[2]);
    }
    if (world.locIndex.contains(id)) {
        addError(lineNo, "duplicate location ID " + tokens[0]);
        return;
    }
    // a bad record with a readable ID is still added, so roads to it don't
    // give extra errors (the file is rejected anyway)
    Location place;
    place.id = id;
    if (n >= 2) {
        place.name = tokens[1];
    }
    place.type = type;
    int loc = world.env.addLocation(place);
    world.locIndex.insert(id, loc);
}

void ScenarioLoader::parseConnection(int lineNo, Str tokens[], int n, World& world) {
    if (n != 5) {
        addError(lineNo, "connection needs 5 fields (id a b cost status), found " + to_string(n));
        return;
    }
    int id = 0, aId = 0, bId = 0, cost = 0;
    if (!parseInt(tokens[0], id) || !parseInt(tokens[1], aId) || !parseInt(tokens[2], bId)
        || !parseInt(tokens[3], cost)) {
        addError(lineNo, "connection has a field that is not a number");
        return;
    }
    bool ok = true;
    ConnStatus status = ConnStatus::OPEN;
    if (!fromString(tokens[4], status)) {
        addError(lineNo, "connection " + tokens[0] + " has unknown status " + tokens[4]);
        ok = false;
    }
    if (world.connIndex.contains(id)) {
        addError(lineNo, "duplicate connection ID " + tokens[0]);
        ok = false;
    }
    int a = NO_INDEX, b = NO_INDEX;
    if (!world.locIndex.find(aId, a)) {
        addError(lineNo, "connection " + tokens[0] + " refers to missing location " + tokens[1]);
        ok = false;
    }
    if (!world.locIndex.find(bId, b)) {
        addError(lineNo, "connection " + tokens[0] + " refers to missing location " + tokens[2]);
        ok = false;
    }
    if (aId == bId) {
        addError(lineNo, "connection " + tokens[0] + " is a self-loop (" + tokens[1] + " to " + tokens[2] + ")");
        ok = false;
    }
    if (cost <= 0) {
        addError(lineNo, "connection " + tokens[0] + " has cost " + tokens[3] + " (must be > 0)");
        ok = false;
    }
    if (!ok) {
        return;
    }
    Connection road;
    road.id = id;
    road.a = a;
    road.b = b;
    road.cost = cost;
    road.status = status;
    int c = world.env.addConnection(road);
    world.connIndex.insert(id, c);
}

void ScenarioLoader::parseRobot(int lineNo, Str tokens[], int n, World& world) {
    if (n != 5) {
        addError(lineNo, "robot needs 5 fields (id start capability max initial), found " + to_string(n));
        return;
    }
    int id = 0, startId = 0, maxBattery = 0, battery = 0;
    if (!parseInt(tokens[0], id) || !parseInt(tokens[1], startId) || !parseInt(tokens[3], maxBattery)
        || !parseInt(tokens[4], battery)) {
        addError(lineNo, "robot has a field that is not a number");
        return;
    }
    bool ok = true;
    Capability cap = Capability::GENERAL;
    if (!fromString(tokens[2], cap)) {
        addError(lineNo, "robot " + tokens[0] + " has unknown capability " + tokens[2]);
        ok = false;
    }
    if (world.robotIndex.contains(id)) {
        addError(lineNo, "duplicate robot ID " + tokens[0]);
        ok = false;
    }
    int start = NO_INDEX;
    if (!world.locIndex.find(startId, start)) {
        addError(lineNo, "robot " + tokens[0] + " starts at missing location " + tokens[1]);
        ok = false;
    }
    if (maxBattery <= 0 || battery < 0 || battery > maxBattery) {
        addError(lineNo, "robot " + tokens[0] + " battery " + tokens[4] + "/" + tokens[3]
                 + " out of range (need 0 <= initial <= max, max > 0)");
        ok = false;
    }
    if (!ok) {
        return;
    }
    world.robots.push_back(Robot(id, start, cap, maxBattery, battery));
    world.robotIndex.insert(id, world.robots.size() - 1);
}

void ScenarioLoader::parseRequest(int lineNo, Str tokens[], int n, World& world) {
    if (n != 6) {
        addError(lineNo, "request needs 6 fields (id time location category urgency duration), found "
                 + to_string(n));
        return;
    }
    int id = 0, time = 0, locId = 0, urgency = 0, duration = 0;
    if (!parseInt(tokens[0], id) || !parseInt(tokens[1], time) || !parseInt(tokens[2], locId)
        || !parseInt(tokens[4], urgency) || !parseInt(tokens[5], duration)) {
        addError(lineNo, "request has a field that is not a number");
        return;
    }
    bool ok = true;
    Category cat = Category::MEDICAL;
    if (!fromString(tokens[3], cat)) {
        addError(lineNo, "request " + tokens[0] + " has unknown category " + tokens[3]);
        ok = false;
    }
    if (world.requestIndex.contains(id)) {
        addError(lineNo, "duplicate request ID " + tokens[0]);
        ok = false;
    }
    int loc = NO_INDEX;
    if (!world.locIndex.find(locId, loc)) {
        addError(lineNo, "request " + tokens[0] + " is at missing location " + tokens[2]);
        ok = false;
    }
    if (time < 0) {
        addError(lineNo, "request " + tokens[0] + " has negative report time " + tokens[1]);
        ok = false;
    }
    if (urgency < 1 || urgency > 5) {
        addError(lineNo, "request " + tokens[0] + " has urgency " + tokens[4] + " (must be 1 to 5)");
        ok = false;
    }
    if (duration <= 0) {
        addError(lineNo, "request " + tokens[0] + " has duration " + tokens[5] + " (must be > 0)");
        ok = false;
    }
    if (!ok) {
        return;
    }
    world.requests.push_back(Request(id, time, loc, cat, urgency, duration));
    world.requestIndex.insert(id, world.requests.size() - 1);
}

void ScenarioLoader::parseEvent(int lineNo, Str tokens[], int n, World& world) {
    if (n < 3 || n > 4) {
        addError(lineNo, "event needs 3 or 4 fields (time TYPE ref [value]), found " + to_string(n));
        return;
    }
    EventType type = EventType::BLOCK;
    if (!fromString(tokens[1], type)) {
        addError(lineNo, "unknown event type " + tokens[1]);
        return;
    }
    int time = 0, ref = 0;
    if (!parseInt(tokens[0], time) || !parseInt(tokens[2], ref)) {
        addError(lineNo, "event has a field that is not a number");
        return;
    }
    if (time < 0) {
        addError(lineNo, "event has negative time " + tokens[0]);
        return;
    }
    int value = 0;
    if (type == EventType::SET_URGENCY) {
        if (n != 4 || !parseInt(tokens[3], value)) {
            addError(lineNo, "SET_URGENCY needs a new urgency (a number)");
            return;
        }
        if (value < 1 || value > 5) {
            addError(lineNo, "SET_URGENCY urgency " + tokens[3] + " (must be 1 to 5)");
            return;
        }
    } else if (n != 3) {
        addError(lineNo, "event " + tokens[1] + " takes 3 fields, found " + to_string(n));
        return;
    }
    // the reference is checked later, in validateReferences
    Event e;
    e.time = time;
    e.type = type;
    e.refId = ref;
    e.value = value;
    e.line = lineNo;
    world.events.push_back(e);
}

void ScenarioLoader::validateReferences(World& world) {
    for (int i = 0; i < world.events.size(); i++) {
        Event& e = world.events[i];
        Str ref = to_string(e.refId);
        Str name = toString(e.type);
        if (e.type == EventType::BLOCK || e.type == EventType::UNBLOCK) {
            if (!world.connIndex.find(e.refId, e.refIndex)) {
                addError(e.line, name + " refers to missing connection " + ref);
            }
        } else if (e.type == EventType::STATION_DOWN || e.type == EventType::STATION_UP) {
            if (!world.locIndex.find(e.refId, e.refIndex)) {
                addError(e.line, name + " refers to missing location " + ref);
            } else if (world.env.locations[e.refIndex].type != LocationType::CHARGING) {
                addError(e.line, name + " on location " + ref + ", which is not a CHARGING station");
            }
        } else if (e.type == EventType::SET_URGENCY) {
            if (!world.requestIndex.find(e.refId, e.refIndex)) {
                addError(e.line, "SET_URGENCY refers to missing request " + ref);
            }
        } else {
            if (!world.robotIndex.find(e.refId, e.refIndex)) {
                addError(e.line, name + " refers to missing robot " + ref);
            }
        }
        if (e.time > world.params.maxSteps) {
            addWarning(e.line, "event at time " + to_string(e.time) + " is after max_steps "
                       + to_string(world.params.maxSteps) + " and will never happen");
        }
    }
}

void ScenarioLoader::sortAndIndex(World& world) {
    // stable sorts: same time keeps file order
    mergeSort(world.requests, earlierRequest);
    mergeSort(world.events, earlierEvent);

    // robots in ID order: sort the IDs, then look each one up
    DynamicArray<int> ids;
    for (int i = 0; i < world.robots.size(); i++) {
        ids.push_back(world.robots[i].id);
    }
    mergeSort(ids, smallerInt);
    world.robotsById.clear();
    for (int i = 0; i < ids.size(); i++) {
        int ri = NO_INDEX;
        world.robotIndex.find(ids[i], ri);
        world.robotsById.push_back(ri);
    }

    // requests moved, so rebuild their map and the SET_URGENCY references
    world.requestIndex.init(world.requests.size());
    for (int i = 0; i < world.requests.size(); i++) {
        world.requestIndex.insert(world.requests[i].id, i);
    }
    for (int i = 0; i < world.events.size(); i++) {
        if (world.events[i].type == EventType::SET_URGENCY) {
            world.requestIndex.find(world.events[i].refId, world.events[i].refIndex);
        }
    }
}
