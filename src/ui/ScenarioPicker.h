// File:    src/ui/ScenarioPicker.h
// Owner:   Rabia (GUI)
// Purpose: The start screen: lists every .txt file under data/ (scenarios
//          and invalid files) and shows the loader's errors, with
//          their line numbers, when a file fails to load.
#ifndef RESQGRID_SCENARIO_PICKER_H
#define RESQGRID_SCENARIO_PICKER_H

#include <SFML/Graphics.hpp>
#include "Assets.h"
#include "Session.h"

class ScenarioPicker {
public:
    DynamicArray<Str> files;
    Str failedFile;               // last file that did not load

    void scan(const Str& exeDir);
    int fileAt(sf::Vector2f mouse) const;
    void draw(sf::RenderWindow& window, const Assets& assets, const Session& s, sf::Vector2f mouse);

private:
    sf::FloatRect rowBox(int i) const;
};

#endif // RESQGRID_SCENARIO_PICKER_H
