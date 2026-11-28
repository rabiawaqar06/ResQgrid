// File:    src/ui/Session.cpp
// Owner:   Rabia (GUI)
// Purpose: Loading, stepping and resetting the simulation for the GUI.
#include "Session.h"

Session::~Session() {
    delete simulation;
}

bool Session::load(const Str& path) {
    Simulation* next = new Simulation();
    next->log().setConsole(false);       // the GUI shows the log itself
    next->log().setKeepNew(true);
    if (!next->load(path)) {
        loadMessages.clear();
        const ScenarioLoader& loader = next->getLoader();
        for (int i = 0; i < loader.errorCount(); i++) {
            loadMessages.push_back("line " + to_string(loader.error(i).line) + ": " + loader.error(i).text);
        }
        delete next;
        return false;
    }

    bool sameFile = simulation != nullptr && path == fileName;
    delete simulation;
    simulation = next;
    if (!sameFile) {
        layout.compute(simulation->getWorld().env);   // only once per file
    }
    fileName = path;
    loadMessages.clear();
    logStart = 0;
    logSize = 0;
    const ScenarioLoader& loader = simulation->getLoader();
    for (int i = 0; i < loader.warningCount(); i++) {
        addLogLine("load warning: line " + to_string(loader.warning(i).line) + ": " + loader.warning(i).text);
    }
    snapshot();
    return true;
}

bool Session::reset() {
    if (simulation == nullptr) {
        return false;
    }
    Str path = fileName;
    return load(path);
}

void Session::step(Effects& fx) {
    if (isFinished()) {
        return;
    }
    snapshot();
    simulation->step();
    if (simulation->isFinished()) {
        simulation->getStats().writeToLog(simulation->log());   // same STATS lines as the terminal
    }
    collectLines(&fx);
}

void Session::runToEnd(Effects& fx) {
    while (!isFinished()) {
        simulation->step();
        if (simulation->isFinished()) {
            simulation->getStats().writeToLog(simulation->log());
        }
        collectLines(nullptr);          // keep the log, but no effects for skipped steps
    }
    snapshot();                         // no movement to animate after a jump
    fx.clear();
}

void Session::snapshot() {
    const World& w = simulation->getWorld();
    int n = w.robots.size();
    prevLoc.assign(n, NO_INDEX);
    prevConn.assign(n, NO_INDEX);
    prevProg.assign(n, 0);
    for (int i = 0; i < n; i++) {
        prevLoc[i] = w.robots[i].location;
        prevConn[i] = w.robots[i].onConn;
        prevProg[i] = w.robots[i].progress;
    }
}

void Session::collectLines(Effects* fx) {
    Logger& log = simulation->log();
    for (int i = 0; i < log.newLineCount(); i++) {
        addLogLine(log.newLine(i));
        if (fx != nullptr) {
            fx->addFromLine(log.newLine(i), simulation->getWorld());
        }
    }
    log.clearNewLines();
}

void Session::addLogLine(const Str& line) {
    if (logSize < LOG_CAPACITY) {
        logRing[(logStart + logSize) % LOG_CAPACITY] = line;
        logSize++;
    } else {
        logRing[logStart] = line;       // overwrite the oldest line
        logStart = (logStart + 1) % LOG_CAPACITY;
    }
}
