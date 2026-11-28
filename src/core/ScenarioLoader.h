// File:    src/core/ScenarioLoader.h
// Owner:   Rabia
// Purpose: Reads a scenario file, checks every record and builds the World.
//          It collects EVERY error with its line number; errors reject the
//          file, warnings don't.
//
// Format: '#' lines and blank lines are skipped; optional SCENARIO name;
// PARAM key value; sections "KEYWORD count" followed by exactly count records
// (LOCATIONS, CONNECTIONS, ROBOTS, REQUESTS, EVENTS); the file ends with END.
#ifndef RESQGRID_SCENARIO_LOADER_H
#define RESQGRID_SCENARIO_LOADER_H

#include <fstream>
#include "Types.h"
#include "World.h"
#include "../containers/DynamicArray.h"

struct LoadMessage {
    int line = 0;       // line in the file (0 = whole file, e.g. missing END)
    Str text;
};

class ScenarioLoader {
public:
    static const int MAX_TOKENS = 16;   // more fields than this is an error anyway

    // empty `world`, read the file into it; true only if there were no errors
    bool load(const Str& path, World& world);

    int errorCount() const   { return errors.size(); }
    int warningCount() const { return warnings.size(); }
    const LoadMessage& error(int i) const   { return errors[i]; }
    const LoadMessage& warning(int i) const { return warnings[i]; }

    // "error: line <n>: <text>" for every error, then "warning: ..." lines
    void printMessages(ostream& out) const;

    // split a line on spaces and tabs into tokens; returns how many (at most maxTokens)
    static int tokenize(const Str& line, Str tokens[], int maxTokens);

    // whole-string int with an optional '-'; false on "", "12a", "3.5" or overflow
    static bool parseInt(const Str& s, int& out);

private:
    void addError(int lineNo, const Str& text);
    void addWarning(int lineNo, const Str& text);

    void readFile(ifstream& file, World& world);
    int  startSection(int lineNo, Str tokens[], int n, World& world, int& count);
    void parseRecord(int section, int lineNo, Str tokens[], int n, World& world);
    void checkCount(int section, const Str& name, int headerLine, int expected, int got);
    void warnMissingParams(const bool seen[], const Params& p);

    // one parser per record kind; each checks its own fields
    void parseParam(int lineNo, Str tokens[], int n, World& world);
    void parseLocation(int lineNo, Str tokens[], int n, World& world);
    void parseConnection(int lineNo, Str tokens[], int n, World& world);
    void parseRobot(int lineNo, Str tokens[], int n, World& world);
    void parseRequest(int lineNo, Str tokens[], int n, World& world);
    void parseEvent(int lineNo, Str tokens[], int n, World& world);

    // event references, station events only on chargers, events after max_steps
    void validateReferences(World& world);

    // stable sort requests and events by time, fill robotsById, rebuild requestIndex
    void sortAndIndex(World& world);

    DynamicArray<LoadMessage> errors;
    DynamicArray<LoadMessage> warnings;
};

#endif // RESQGRID_SCENARIO_LOADER_H
