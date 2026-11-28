// File:    tests/test_loader.cpp
// Owner:   Rabia
// Purpose: Tests for HashMap and ScenarioLoader (tokenize, parseInt, the three
//          invalid files, the valid scenarios). CMake sets RESQGRID_DATA_DIR.
#include <iostream>
#include <fstream>
#include "containers/HashMap.h"
#include "core/ScenarioLoader.h"
#include "core/World.h"

static int g_checks = 0, g_failed = 0;
#define CHECK(cond) do { ++g_checks; if (!(cond)) { ++g_failed; \
    cerr << "FAIL " << __FILE__ << ":" << __LINE__ << "  " #cond "\n"; } } while (0)

static Str dataFile(const Str& name) {
    return Str(RESQGRID_DATA_DIR) + "/" + name;
}

static void testHashMapBasics() {
    // find before init() must not crash
    HashMap<int> empty;
    int v = -5;
    CHECK(!empty.find(3, v));
    CHECK(!empty.contains(3));
    CHECK(empty.size() == 0);

    // bucket count is a prime >= 2 * n
    HashMap<int> m;
    m.init(100);
    CHECK(m.bucketCount() == 211);
    HashMap<int> tiny;
    tiny.init(0);
    CHECK(tiny.bucketCount() == 2);

    bool allIn = true;
    for (int i = 1; i <= 100; i++) {
        if (!m.insert(i, i * 10)) {
            allIn = false;
        }
    }
    CHECK(allIn);
    CHECK(m.size() == 100);

    // a duplicate is refused and does not overwrite
    CHECK(!m.insert(50, 999));
    CHECK(m.find(50, v) && v == 500);
    CHECK(m.size() == 100);

    bool allFound = true;
    for (int i = 1; i <= 100; i++) {
        if (!m.find(i, v) || v != i * 10) {
            allFound = false;
        }
    }
    CHECK(allFound);
    CHECK(!m.find(1000, v));
    CHECK(!m.contains(0));
}

static void testHashMapCollisions() {
    int v = 0;
    HashMap<int> s;
    s.init(3);                      // 7 buckets
    CHECK(s.insert(1, 11));
    CHECK(s.insert(7, 77));
    CHECK(s.insert(1000, 5));
    CHECK(s.insert(8, 88));         // same bucket as 1
    CHECK(s.insert(-3, 33));
    CHECK(s.insert(-10, 100));      // same bucket as -3
    CHECK(!s.insert(-3, 0));
    CHECK(s.find(1, v) && v == 11);
    CHECK(s.find(8, v) && v == 88);
    CHECK(s.find(1000, v) && v == 5);
    CHECK(s.find(-3, v) && v == 33);
    CHECK(s.find(-10, v) && v == 100);
    CHECK(!s.find(-4, v));

    HashMap<int> one;
    one.init(1);
    CHECK(one.insert(42, 0));
    CHECK(one.contains(42));
    CHECK(one.size() == 1);

    // clear keeps the buckets and removes the keys
    s.clear();
    CHECK(s.size() == 0);
    CHECK(s.bucketCount() == 7);
    CHECK(!s.contains(1));
    CHECK(s.insert(1, 12));
    CHECK(s.find(1, v) && v == 12);
}

static void testTokenize() {
    Str t[ScenarioLoader::MAX_TOKENS];
    int max = ScenarioLoader::MAX_TOKENS;
    CHECK(ScenarioLoader::tokenize("  1   Junction_1 JUNCTION ", t, max) == 3);
    CHECK(t[0] == "1" && t[1] == "Junction_1" && t[2] == "JUNCTION");
    CHECK(ScenarioLoader::tokenize("", t, max) == 0);
    CHECK(ScenarioLoader::tokenize("    ", t, max) == 0);
    CHECK(ScenarioLoader::tokenize("\ta\tb  \r", t, max) == 2);    // tabs, Windows line end
    CHECK(t[0] == "a" && t[1] == "b");
    CHECK(ScenarioLoader::tokenize("x", t, max) == 1 && t[0] == "x");
    CHECK(ScenarioLoader::tokenize("a b c d", t, 2) == 2);         // stops at maxTokens
}

static void testParseInt() {
    int v = 0;
    CHECK(ScenarioLoader::parseInt("42", v) && v == 42);
    CHECK(ScenarioLoader::parseInt("-3", v) && v == -3);
    CHECK(ScenarioLoader::parseInt("0", v) && v == 0);
    CHECK(ScenarioLoader::parseInt("2147483647", v) && v == 2147483647);
    CHECK(ScenarioLoader::parseInt("-2147483648", v) && v == -2147483647 - 1);
    v = 99;
    CHECK(!ScenarioLoader::parseInt("", v));
    CHECK(!ScenarioLoader::parseInt("-", v));
    CHECK(!ScenarioLoader::parseInt("4x", v));
    CHECK(!ScenarioLoader::parseInt("12a", v));
    CHECK(!ScenarioLoader::parseInt("3.5", v));
    CHECK(!ScenarioLoader::parseInt("abc", v));
    CHECK(!ScenarioLoader::parseInt("2147483648", v));
    CHECK(!ScenarioLoader::parseInt("99999999999", v));
    CHECK(v == 99);                 // untouched on failure
}

// true if the loader has exactly these error (or warning) line numbers, in any order
static bool sameLines(const ScenarioLoader& loader, bool wantErrors, const int lines[], int count) {
    int have = wantErrors ? loader.errorCount() : loader.warningCount();
    if (have != count) {
        return false;
    }
    for (int i = 0; i < count; i++) {
        bool found = false;
        for (int j = 0; j < have; j++) {
            int lineNo = wantErrors ? loader.error(j).line : loader.warning(j).line;
            if (lineNo == lines[i]) {
                found = true;
            }
        }
        if (!found) {
            return false;
        }
    }
    return true;
}

// LOCATIONS 6 with 5 records (line 27), ROBOTS 2 with 3 records (line 41)
static void testInvalid01(ScenarioLoader& loader, World& world) {
    CHECK(!loader.load(dataFile("invalid/invalid_01_count_mismatch.txt"), world));
    int errorLines[2] = {27, 41};
    CHECK(sameLines(loader, true, errorLines, 2));
    CHECK(loader.warningCount() == 0);
}

// 18 errors; the event at 999 > max_steps 50 is only a warning
static void testInvalid02(ScenarioLoader& loader, World& world) {
    CHECK(!loader.load(dataFile("invalid/invalid_02_bad_values_and_references.txt"), world));
    int errorLines[18] = {48, 51, 58, 60, 62, 64, 69, 71, 73, 78, 80, 82, 84, 88, 90, 92, 94, 98};
    int warningLines[1] = {96};
    CHECK(sameLines(loader, true, errorLines, 18));
    CHECK(sameLines(loader, false, warningLines, 1));
}

// bad PARAM value, VEHICLES, missing field, extra field, ROBOTS without count,
// text location, no END (line 0). Warnings: PARAM weather + 3 missing PARAMs.
static void testInvalid03(ScenarioLoader& loader, World& world) {
    CHECK(!loader.load(dataFile("invalid/invalid_03_broken_structure.txt"), world));
    int errorLines[7] = {27, 32, 38, 44, 47, 52, 0};
    int warningLines[4] = {29, 0, 0, 0};
    CHECK(sameLines(loader, true, errorLines, 7));
    CHECK(sameLines(loader, false, warningLines, 4));
}

// errors are printed first, then warnings
static void testPrintMessages(const ScenarioLoader& loader) {
    Str fileName = dataFile("../output/test_loader_messages.txt");
    ofstream out(fileName);
    loader.printMessages(out);
    out.close();

    ifstream in(fileName);
    Str line;
    int errorLines = 0;
    int warningLines = 0;
    bool firstIsError = false;
    int n = 0;
    while (getline(in, line)) {
        if (line.compare(0, 12, "error: line ") == 0) {
            errorLines++;
            if (n == 0) {
                firstIsError = true;
            }
        } else if (line.compare(0, 14, "warning: line ") == 0) {
            warningLines++;
        }
        n++;
    }
    in.close();
    CHECK(firstIsError);
    CHECK(errorLines == 7 && warningLines == 4 && n == 11);
}

static void testInvalidFiles() {
    World world;
    ScenarioLoader loader;
    testInvalid01(loader, world);
    testInvalid02(loader, world);
    testInvalid03(loader, world);
    testPrintMessages(loader);

    CHECK(!loader.load(dataFile("no_such_file.txt"), world));
    CHECK(loader.errorCount() == 1);
}

// requests and events by time, robotsById by robot ID
static bool isSorted(const World& world) {
    for (int i = 1; i < world.requests.size(); i++) {
        if (world.requests[i - 1].reportTime > world.requests[i].reportTime) {
            return false;
        }
    }
    for (int i = 1; i < world.events.size(); i++) {
        if (world.events[i - 1].time > world.events[i].time) {
            return false;
        }
    }
    for (int i = 1; i < world.robotsById.size(); i++) {
        if (world.robots[world.robotsById[i - 1]].id >= world.robots[world.robotsById[i]].id) {
            return false;
        }
    }
    return true;
}

// the file ID of whatever event e points at
static int refIdOf(const World& world, const Event& e) {
    if (e.type == EventType::BLOCK || e.type == EventType::UNBLOCK) {
        return world.env.connections[e.refIndex].id;
    }
    if (e.type == EventType::STATION_DOWN || e.type == EventType::STATION_UP) {
        return world.env.locations[e.refIndex].id;
    }
    if (e.type == EventType::SET_URGENCY) {
        return world.requests[e.refIndex].id;
    }
    return world.robots[e.refIndex].id;
}

// requestIndex and every event reference point at the right record after sorting
static bool mapsMatch(const World& world) {
    for (int i = 0; i < world.requests.size(); i++) {
        int qi = NO_INDEX;
        if (!world.requestIndex.find(world.requests[i].id, qi) || qi != i) {
            return false;
        }
    }
    for (int i = 0; i < world.events.size(); i++) {
        if (refIdOf(world, world.events[i]) != world.events[i].refId) {
            return false;
        }
    }
    return true;
}

static bool loadsWithCounts(const Str& name, int locs, int conns, int robots, int reqs, int events) {
    World world;
    ScenarioLoader loader;
    bool ok = loader.load(dataFile(name), world);
    if (!ok || loader.warningCount() != 0) {
        cerr << name << ":\n";
        loader.printMessages(cerr);
    }
    return ok && loader.errorCount() == 0 && loader.warningCount() == 0
        && world.env.locationCount() == locs && world.env.connectionCount() == conns
        && world.robots.size() == robots && world.robotsById.size() == robots
        && world.requests.size() == reqs && world.events.size() == events
        && isSorted(world) && mapsMatch(world);
}

static void testValidFiles() {
    CHECK(loadsWithCounts("scenario_provided.txt", 56, 117, 12, 60, 20));
    CHECK(loadsWithCounts("scenario_01_tiny_trace.txt", 8, 11, 3, 4, 1));
    CHECK(loadsWithCounts("scenario_02_cutoff_locations.txt", 12, 18, 4, 6, 3));
    CHECK(loadsWithCounts("scenario_03_ties_and_conflicts.txt", 10, 14, 6, 10, 0));
    CHECK(loadsWithCounts("scenario_04_dynamic_events.txt", 20, 34, 6, 24, 13));
    CHECK(loadsWithCounts("scenario_05_stress.txt", 120, 260, 24, 150, 60));
}

// Scenario 04 lists its events out of order: check the stable sort exactly,
// then load another file into the same World
static void testSortAndReload() {
    World world;
    ScenarioLoader loader;
    CHECK(loader.load(dataFile("scenario_04_dynamic_events.txt"), world));
    int times[13] = {3, 4, 5, 6, 8, 8, 8, 8, 12, 15, 25, 30, 60};
    int refs[13]  = {29, 5, 1, 16, 10, 10, 33, 33, 6, 1, 16, 1, 3};
    EventType types[13] = {EventType::BLOCK, EventType::SET_URGENCY, EventType::ROBOT_OFFLINE,
                           EventType::STATION_DOWN, EventType::BLOCK, EventType::UNBLOCK,
                           EventType::UNBLOCK, EventType::BLOCK, EventType::BLOCK,
                           EventType::UNBLOCK, EventType::STATION_UP, EventType::ROBOT_ONLINE,
                           EventType::SET_URGENCY};
    bool order = world.events.size() == 13;
    for (int i = 0; order && i < 13; i++) {
        const Event& e = world.events[i];
        if (e.time != times[i] || e.refId != refs[i] || e.type != types[i]) {
            order = false;
        }
    }
    CHECK(order);
    CHECK(world.events[1].value == 5);
    CHECK(world.params.speed == 2 && world.params.maxSteps == 200);
    CHECK(world.params.agingInterval == 50 && world.params.lowBatteryPercent == 30);

    // loading again into the same World starts from empty
    CHECK(loader.load(dataFile("scenario_01_tiny_trace.txt"), world));
    CHECK(world.env.locationCount() == 8 && world.robots.size() == 3 && world.events.size() == 1);
    CHECK(world.scenarioName == "tiny_trace_01");
}

int main() {
    cout << "test_loader\n";
    testHashMapBasics();
    testHashMapCollisions();
    testTokenize();
    testParseInt();
    testInvalidFiles();
    testValidFiles();
    testSortAndReload();
    cout << g_checks << " checks, " << g_failed << " failed\n";
    return g_failed == 0 ? 0 : 1;
}
