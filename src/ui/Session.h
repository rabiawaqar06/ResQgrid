// File:    src/ui/Session.h
// Owner:   Rabia (GUI)
// Purpose: Owns the running Simulation for the GUI. The GUI never changes the
//          World itself: it only calls step() here and reads World.
//          After every step it collects the new log lines (for the log panel
//          and the effects) and remembers where each robot was before the step
//          (for smooth movement).
#ifndef RESQGRID_SESSION_H
#define RESQGRID_SESSION_H

#include "../core/Simulation.h"
#include "../containers/DynamicArray.h"
#include "MapLayout.h"
#include "Effects.h"

const int LOG_CAPACITY = 200;

class Session {
public:
    MapLayout layout;
    Str fileName;
    DynamicArray<Str> loadMessages;      // loader errors of the last failed load

    // robot positions before the last step (location, road, progress)
    DynamicArray<int> prevLoc;
    DynamicArray<int> prevConn;
    DynamicArray<int> prevProg;

    Session() {}
    ~Session();
    Session(const Session&) = delete;
    Session& operator=(const Session&) = delete;

    // true if the file loaded; on failure the old simulation is kept
    bool load(const Str& path);
    bool reset();
    void step(Effects& fx);
    void runToEnd(Effects& fx);

    bool isLoaded() const   { return simulation != nullptr; }
    bool isFinished() const { return simulation == nullptr || simulation->isFinished(); }
    const Simulation& sim() const { return *simulation; }
    const World& world() const    { return simulation->getWorld(); }

    int logCount() const { return logSize; }
    const Str& logLine(int i) const { return logRing[(logStart + i) % LOG_CAPACITY]; }

private:
    Simulation* simulation = nullptr;
    Str logRing[LOG_CAPACITY];
    int logStart = 0;
    int logSize = 0;

    void snapshot();
    void collectLines(Effects* fx);
    void addLogLine(const Str& line);
};

#endif // RESQGRID_SESSION_H
