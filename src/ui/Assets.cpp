// File:    src/ui/Assets.cpp
// Owner:   Rabia (GUI)
// Purpose: Finding and loading fonts and textures.
#include "Assets.h"

const Str LOCATION_FILES[6] = { "loc_junction", "loc_building", "loc_hospital",
                                "loc_depot", "loc_charging", "loc_command" };
const Str ROBOT_FILES[5] = { "robot_medical", "robot_fire", "robot_supply", "robot_search", "robot_general" };
const Str ICON_FILES[ICON_COUNT] = { "play", "pause", "step", "end", "reset", "open",
                                     "power", "check", "cross", "zz" };

bool Assets::loadTexture(sf::Texture& tex, const Str& name) {
    if (!tex.loadFromFile(dir + "/" + name)) {
        error = "missing " + dir + "/" + name;
        return false;
    }
    tex.setSmooth(false);           // keep the pixels square
    return true;
}

bool Assets::load(const Str& exeDir) {
    // try the working folder first, then folders around the program
    const int TRIES = 6;
    Str places[TRIES] = { "assets", "../assets", "../../assets",
                          exeDir + "/assets", exeDir + "/../assets", exeDir + "/../../assets" };
    bool found = false;
    for (int i = 0; i < TRIES && !found; i++) {
        if (title.openFromFile(places[i] + "/fonts/PixelifySans.ttf")) {
            dir = places[i];
            found = true;
        }
    }
    if (!found) {
        error = "cannot find the assets folder (run from the ResQgrid folder)";
        return false;
    }
    if (!mono.openFromFile(dir + "/fonts/VT323-Regular.ttf")) {
        error = "missing " + dir + "/fonts/VT323-Regular.ttf";
        return false;
    }
    title.setSmooth(false);
    mono.setSmooth(false);

    for (int i = 0; i < 6; i++) {
        if (!loadTexture(location[i], "icons/" + LOCATION_FILES[i] + ".png")) {
            return false;
        }
    }
    for (int i = 0; i < 5; i++) {
        if (!loadTexture(robot[i], "sprites/" + ROBOT_FILES[i] + ".png")) {
            return false;
        }
    }
    if (!loadTexture(request, "icons/request.png")) {
        return false;
    }
    for (int i = 0; i < ICON_COUNT; i++) {
        if (!loadTexture(icon[i], "ui/icon_" + ICON_FILES[i] + ".png")) {
            return false;
        }
    }
    if (!appIcon.loadFromFile(dir + "/sprites/robot_general.png")) {
        error = "missing robot_general.png";
        return false;
    }
    return true;
}
