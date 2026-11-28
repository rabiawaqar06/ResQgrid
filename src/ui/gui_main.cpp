// File:    src/ui/gui_main.cpp
// Owner:   Rabia (GUI)
// Purpose: Entry point of the SFML front end.
//            resqgrid_gui                          start on the scenario picker
//            resqgrid_gui data/scenario_01_tiny_trace.txt
//            resqgrid_gui <file> --test <steps|end> <shot.png> [--select <robotId>]
//                                                  (scripted check: screenshot + numbers)
#include "App.h"

int main(int argc, char* argv[]) {
    App* app = new App();       // big object: keep it off the stack
    int code = app->run(argc, argv);
    delete app;
    return code;
}
