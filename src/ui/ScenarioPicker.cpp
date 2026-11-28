// File:    src/ui/ScenarioPicker.cpp
// Owner:   Rabia (GUI)
// Purpose: Listing data files and drawing the start screen.
#include "ScenarioPicker.h"
#include "Theme.h"
#include "UiDraw.h"
#include "../containers/MergeSort.h"
#include <filesystem>

// scenarios first, then invalid files; by name inside a group
static int groupOf(const Str& path) {
    if (path.find("/invalid/") != Str::npos) {
        return 1;
    }
    return 0;
}

static bool listedBefore(const Str& a, const Str& b) {
    if (groupOf(a) != groupOf(b)) {
        return groupOf(a) < groupOf(b);
    }
    return a < b;
}

void ScenarioPicker::scan(const Str& exeDir) {
    files.clear();
    const int TRIES = 5;
    Str places[TRIES] = { "data", "../data", "../../data", exeDir + "/../data", exeDir + "/../../data" };
    for (int i = 0; i < TRIES; i++) {
        std::error_code ec;
        if (!std::filesystem::is_directory(places[i], ec)) {
            continue;
        }
        std::filesystem::recursive_directory_iterator it(places[i], ec);
        std::filesystem::recursive_directory_iterator end;
        while (!ec && it != end) {
            if (it->is_regular_file() && it->path().extension() == ".txt") {
                files.push_back(it->path().generic_string());
            }
            it.increment(ec);
        }
        break;                          // use the first data folder found
    }
    mergeSort(files, listedBefore);
}

sf::FloatRect ScenarioPicker::rowBox(int i) const {
    return sf::FloatRect({60.f, 230.f + i * 34.f}, {520.f, 30.f});
}

int ScenarioPicker::fileAt(sf::Vector2f mouse) const {
    for (int i = 0; i < files.size(); i++) {
        if (rowBox(i).contains(mouse)) {
            return i;
        }
    }
    return -1;
}

void ScenarioPicker::draw(sf::RenderWindow& window, const Assets& assets, const Session& s, sf::Vector2f mouse) {
    // title with the robot team
    drawText(window, assets.title, "ResQGrid", 60.f, 40.f, 64, ACCENT);
    drawText(window, assets.mono, "AI Rescue Robots  -  pick a scenario to load", 64.f, 120.f, 26, TEXT_COLOR);
    for (int i = 0; i < 5; i++) {
        drawIcon(window, assets.robot[i], {420.f + i * 54.f, 78.f}, 48.f, sf::Color::White);
    }
    for (int i = 1; i < 6; i++) {
        drawIcon(window, assets.location[i], {700.f + i * 50.f, 78.f}, 40.f, sf::Color::White);
    }

    drawText(window, assets.title, "SCENARIO FILES", 60.f, 192.f, 20, ACCENT);
    if (files.size() == 0) {
        drawText(window, assets.mono, "no data/ folder found - start the GUI from the ResQgrid folder", 60.f, 230.f, 22, BAD_COLOR);
    }
    for (int i = 0; i < files.size(); i++) {
        sf::FloatRect r = rowBox(i);
        sf::Color fill = BUTTON_COLOR;
        if (r.contains(mouse)) {
            fill = BUTTON_HOVER;
        }
        drawBox(window, r, fill, PANEL_EDGE);
        sf::Vector2f iconPos(r.position.x + 18.f, r.position.y + 15.f);
        int group = groupOf(files[i]);
        if (group == 0) {
            drawIcon(window, assets.robot[4], iconPos, 22.f, sf::Color::White);
        } else {
            drawIcon(window, assets.icon[ICON_CROSS], iconPos, 14.f, BAD_COLOR);
        }
        drawText(window, assets.mono, files[i], r.position.x + 38.f, r.position.y + 2.f, 22, TEXT_COLOR);
    }

    // errors of the last file that failed to load
    if (s.loadMessages.size() > 0) {
        float x = 640.f;
        float y = 192.f;
        float h = 72.f + s.loadMessages.size() * 22.f;
        drawBox(window, sf::FloatRect({x - 14.f, y - 10.f}, {(float)window.getSize().x - x - 20.f, h}),
                sf::Color(40, 22, 30), BAD_COLOR);
        drawText(window, assets.title, "Could not load " + failedFile, x, y, 20, BAD_COLOR);
        drawText(window, assets.mono, to_string(s.loadMessages.size()) + " error(s):", x, y + 28.f, 22, TEXT_COLOR);
        for (int i = 0; i < s.loadMessages.size(); i++) {
            drawText(window, assets.mono, s.loadMessages[i], x, y + 52.f + i * 22.f, 22, ACCENT);
        }
    }
    Str hint = "click a file to load it    Esc: back to the map";
    drawText(window, assets.mono, hint, 60.f, (float)window.getSize().y - 40.f, 20, DIM_TEXT);
}
