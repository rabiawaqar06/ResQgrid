// File:    src/ui/Assets.h
// Owner:   Rabia (GUI)
// Purpose: Loads the two fonts and every pixel-art texture once at start.
//          Looks for the assets/ folder next to the program or a few levels up.
#ifndef RESQGRID_ASSETS_H
#define RESQGRID_ASSETS_H

#include <SFML/Graphics.hpp>
#include "../core/Types.h"

// UI icon numbers (assets/ui/icon_<name>.png)
const int ICON_PLAY = 0;
const int ICON_PAUSE = 1;
const int ICON_STEP = 2;
const int ICON_END = 3;
const int ICON_RESET = 4;
const int ICON_OPEN = 5;
const int ICON_POWER = 6;
const int ICON_CHECK = 7;
const int ICON_CROSS = 8;
const int ICON_ZZ = 9;
const int ICON_COUNT = 10;

class Assets {
public:
    sf::Font title;                 // Pixelify Sans: headings and buttons
    sf::Font mono;                  // VT323: numbers, details and the log
    sf::Texture location[6];        // by LocationType
    sf::Texture robot[5];           // by Capability
    sf::Texture request;            // white speech bubble, tinted by urgency
    sf::Texture icon[ICON_COUNT];
    sf::Image appIcon;
    Str dir;                        // the assets folder that was found
    Str error;                      // what is missing, if load() failed

    // exeDir: folder of the running program (to find assets/ from anywhere)
    bool load(const Str& exeDir);

private:
    bool loadTexture(sf::Texture& tex, const Str& name);
};

#endif // RESQGRID_ASSETS_H
