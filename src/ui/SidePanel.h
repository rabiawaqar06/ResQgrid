// File:    src/ui/SidePanel.h
// Owner:   Rabia (GUI)
// Purpose: The right-hand panel: live statistics (read from the World and the
//          simulation's counters), details of the selected robot / request /
//          location, and the last 200 log lines, coloured by kind.
#ifndef RESQGRID_SIDE_PANEL_H
#define RESQGRID_SIDE_PANEL_H

#include <SFML/Graphics.hpp>
#include "Assets.h"
#include "Session.h"
#include "MapView.h"

class SidePanel {
public:
    void draw(sf::RenderWindow& window, sf::FloatRect area, const Assets& assets, const Session& s, Selection sel);
    void scrollBy(int lines);

private:
    int scroll = 0;               // log lines scrolled back from the newest

    float drawStats(sf::RenderWindow& window, float x, float y, float width, const Assets& assets, const Session& s);
    float drawSelection(sf::RenderWindow& window, float x, float y, const Assets& assets, const Session& s, Selection sel);
    void drawLog(sf::RenderWindow& window, sf::FloatRect box, const Assets& assets, const Session& s);
};

// "12.3"
Str oneDecimal(double v);

#endif // RESQGRID_SIDE_PANEL_H
