// File:    src/main.cpp
// Owner:   Farwa (menu rewritten by Rabia)
// Purpose: Entry point.
//            resqgrid                                   menu mode: asks for a file,
//                                                       then run / show from a menu
//            resqgrid <file> [--log <path>] [--quiet]   runs the whole scenario
// Exit codes (command-line mode): 0 ok, 1 bad arguments, 2 invalid scenario,
// 3 cannot open the log file. The show functions only READ the World.
#include <iostream>
#include <cstring>
#include <string>
#include "core/Types.h"
#include "core/Simulation.h"

// remove spaces, tabs and '\r' at both ends
static Str trim(const Str& s) {
    int start = 0;
    int end = (int)s.size();
    if (s.compare(0, 3, "\xEF\xBB\xBF") == 0) {
        start = 3;      // PowerShell puts a UTF-8 BOM in front of piped input
    }
    while (start < end && (s[start] == ' ' || s[start] == '\t')) {
        start++;
    }
    while (end > start && (s[end - 1] == ' ' || s[end - 1] == '\t' || s[end - 1] == '\r')) {
        end--;
    }
    return s.substr(start, end - start);
}

// one trimmed line from the keyboard; false when the input has ended
static bool readLine(Str& line) {
    if (!getline(cin, line)) {
        return false;
    }
    line = trim(line);
    return true;
}

static void printLoaded(const Str& fileName, const World& w) {
    cout << "Loaded " << fileName << ": "
         << w.env.locationCount() << " locations, "
         << w.env.connectionCount() << " connections, "
         << w.robots.size() << " robots, "
         << w.requests.size() << " requests, "
         << w.events.size() << " events\n";
}

static void printMap(const World& w) {
    cout << "--- MAP (network version " << w.env.networkVersion << ") ---\n";
    cout << "Locations:\n";
    for (int i = 0; i < w.env.locations.size(); i++) {
        const Location& place = w.env.locations[i];
        cout << "  " << place.id << " " << place.name << " " << toString(place.type);
        if (place.type == LocationType::CHARGING) {
            if (place.stationOpen) {
                cout << " (charger UP)";
            } else {
                cout << " (charger DOWN)";
            }
        }
        cout << "\n";
    }
    cout << "Roads:\n";
    for (int c = 0; c < w.env.connections.size(); c++) {
        const Connection& road = w.env.connections[c];
        cout << "  " << road.id << " " << w.env.locations[road.a].id << "-" << w.env.locations[road.b].id
             << " cost=" << road.cost << " " << toString(road.status) << "\n";
    }
}

static void printRobots(const World& w) {
    cout << "--- ROBOTS ---\n";
    for (int i = 0; i < w.robotsById.size(); i++) {
        const Robot& r = w.robots[w.robotsById[i]];
        cout << "  robot " << r.id << " " << toString(r.capability) << " " << toString(r.state)
             << " battery=" << r.battery << "/" << r.maxBattery;
        if (r.onConn == NO_INDEX) {
            cout << " at=" << w.env.locations[r.location].id;
        } else {
            const Connection& road = w.env.connections[r.onConn];
            cout << " on road " << road.id << " (" << w.env.locations[r.location].id << "->"
                 << w.env.locations[road.other(r.location)].id << ", " << r.progress << "/" << road.cost << ")";
        }
        if (r.assignedRequest != NO_INDEX) {
            cout << " request=" << w.requests[r.assignedRequest].id;
        }
        cout << "\n";
    }
}

static void printOneRequest(const World& w, const Request& q) {
    cout << "  request " << q.id << " " << toString(q.category) << " urgency=" << q.urgency
         << " at=" << w.env.locations[q.location].id << " reported=" << q.reportTime
         << " " << toString(q.state);
    if (q.assignedRobot != NO_INDEX) {
        cout << " robot=" << w.robots[q.assignedRobot].id << " work_left=" << q.remainingWork;
    }
    if (q.state == RequestState::PENDING && q.unreachable) {
        cout << " (unreachable)";
    }
    if (q.state == RequestState::COMPLETED) {
        cout << " done=" << q.completionTime << " response=" << q.responseTime();
    }
    if (q.state == RequestState::FAILED) {
        cout << " reason=" << toString(q.failReason);
    }
    cout << "\n";
}

// group 0 pending, 1 assigned (ASSIGNED or IN_PROGRESS), 2 completed, 3 failed
static int groupOf(const Request& q) {
    if (q.state == RequestState::PENDING) {
        return 0;
    }
    if (q.state == RequestState::ASSIGNED || q.state == RequestState::IN_PROGRESS) {
        return 1;
    }
    if (q.state == RequestState::COMPLETED) {
        return 2;
    }
    return 3;
}

static void printRequests(const World& w) {
    const Str titles[4] = { "PENDING", "ASSIGNED", "COMPLETED", "FAILED" };
    cout << "--- REQUESTS ---\n";
    for (int g = 0; g < 4; g++) {
        cout << titles[g] << ":\n";
        int count = 0;
        for (int i = 0; i < w.requests.size(); i++) {
            const Request& q = w.requests[i];
            if (q.reported && groupOf(q) == g) {
                printOneRequest(w, q);
                count++;
            }
        }
        if (count == 0) {
            cout << "  none\n";
        }
    }
    int notReported = w.requests.size() - w.nextRequest;
    cout << "not reported yet: " << notReported << "\n";
}

// counts while the run is going; the full statistics once it has finished
static void printStats(const Simulation& sim) {
    if (sim.isFinished()) {
        sim.getStats().print(cout);
        return;
    }
    const World& w = sim.getWorld();
    int counts[4] = { 0, 0, 0, 0 };
    for (int i = 0; i < w.requests.size(); i++) {
        if (w.requests[i].reported) {
            counts[groupOf(w.requests[i])]++;
        }
    }
    int distance = 0;
    int batteryUsed = 0;
    for (int i = 0; i < w.robots.size(); i++) {
        distance += w.robots[i].distanceTravelled;
        batteryUsed += w.robots[i].batteryUsed;
    }
    cout << "--- SO FAR (next step t=" << w.currentTime << ", max_steps " << w.params.maxSteps << ") ---\n"
         << "pending=" << counts[0] << " assigned=" << counts[1] << " completed=" << counts[2]
         << " failed=" << counts[3] << " not_reported=" << (w.requests.size() - w.nextRequest) << "\n"
         << "events left=" << (w.events.size() - w.nextEvent) << " distance=" << distance
         << " battery used=" << batteryUsed << "\n";
}

// steps < 0 means "run to the end"
static void runSteps(Simulation& sim, int steps) {
    if (sim.isFinished()) {
        cout << "the simulation has already finished\n";
        return;
    }
    if (steps < 0) {
        sim.runAll();
    } else {
        for (int i = 0; i < steps && !sim.isFinished(); i++) {
            sim.step();
        }
    }
    if (sim.isFinished()) {
        cout << "simulation finished at t=" << sim.currentTime() << "\n";
        sim.getStats().print(cout);
    }
}

static void printMenu(const Simulation& sim) {
    cout << "\n";
    if (sim.isFinished()) {
        cout << "=== MENU (finished at t=" << sim.currentTime() << ") ===\n";
    } else {
        cout << "=== MENU (next step t=" << sim.currentTime() << ") ===\n";
    }
    cout << "1. run one step\n"
         << "2. run N steps\n"
         << "3. run to the end\n"
         << "4. show the map\n"
         << "5. show robots\n"
         << "6. show requests\n"
         << "7. show statistics so far\n"
         << "8. load another scenario\n"
         << "0. quit\n"
         << "choice: ";
}

// returns true for "load another scenario", false for quit or end of input
static bool runMenu(Simulation& sim) {
    while (true) {
        printMenu(sim);
        Str line;
        if (!readLine(line)) {
            return false;
        }
        int choice = -1;
        if (!ScenarioLoader::parseInt(line, choice) || choice < 0 || choice > 8) {
            cout << "invalid choice\n";
            continue;
        }
        int steps = 0;
        switch (choice) {
        case 0:
            return false;
        case 1:
            runSteps(sim, 1);
            break;
        case 2:
            cout << "how many steps? ";
            if (!readLine(line)) {
                return false;
            }
            if (!ScenarioLoader::parseInt(line, steps) || steps <= 0) {
                cout << "invalid choice\n";
            } else {
                runSteps(sim, steps);
            }
            break;
        case 3:
            runSteps(sim, -1);
            break;
        case 4:
            printMap(sim.getWorld());
            break;
        case 5:
            printRobots(sim.getWorld());
            break;
        case 6:
            printRequests(sim.getWorld());
            break;
        case 7:
            printStats(sim);
            break;
        case 8:
            return true;
        }
    }
}

// asks until a file loads; each file gets a fresh Simulation
static void menuMode() {
    cout << "Welcome to ResQGrid, the rescue robot simulator!\n";
    while (true) {
        cout << "Scenario file (e.g. data/scenario_provided.txt), or q to quit: ";
        Str fileName;
        if (!readLine(fileName) || fileName == "q") {
            return;
        }
        if (fileName == "") {
            continue;
        }
        Simulation sim;
        if (!sim.load(fileName)) {
            cout << "Could not load " << fileName << " (" << sim.getLoader().errorCount() << " errors):\n";
            sim.getLoader().printMessages(cout);
            continue;
        }
        sim.getLoader().printMessages(cout);    // warnings only
        printLoaded(fileName, sim.getWorld());
        if (!runMenu(sim)) {
            return;
        }
    }
}

static void printUsage() {
    cerr << "Usage: resqgrid                                   (menu)\n"
         << "       resqgrid <scenario_file> [--log <path>] [--quiet]\n";
}

static int commandLineMode(int argc, char* argv[]) {
    Str fileName = "";
    const char* logPath = nullptr;
    bool quiet = false;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--quiet") == 0) {
            quiet = true;
        } else if (strcmp(argv[i], "--log") == 0 && i + 1 < argc) {
            i++;
            logPath = argv[i];
        } else if (argv[i][0] == '-' || fileName != "") {
            cerr << "error: unexpected argument " << argv[i] << "\n";
            printUsage();
            return 1;
        } else {
            fileName = argv[i];
        }
    }
    if (fileName == "") {
        printUsage();
        return 1;
    }

    Simulation sim;
    sim.log().setConsole(!quiet);
    if (logPath != nullptr && !sim.log().openFile(logPath)) {
        cerr << "error: cannot open log file " << logPath << "\n";
        return 3;
    }
    if (!sim.load(fileName)) {
        cerr << "Scenario file is invalid: " << sim.getLoader().errorCount() << " error(s)\n";
        sim.getLoader().printMessages(cerr);
        return 2;
    }
    sim.getLoader().printMessages(cerr);        // warnings only
    printLoaded(fileName, sim.getWorld());

    sim.runAll();
    sim.getStats().print(cout);
    sim.getStats().writeToLog(sim.log());
    return 0;
}

int main(int argc, char* argv[]) {
    if (argc == 1) {
        menuMode();
        return 0;
    }
    return commandLineMode(argc, argv);
}
