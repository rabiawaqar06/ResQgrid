// File:    src/ui/App.h
// Owner:   Rabia (GUI)
// Purpose: The GUI's main loop: reads mouse and keys, runs simulation steps
//          at the chosen speed, and draws the picker or the map screen.
//          It only calls Session::step() / runToEnd() / reset() and reads.
#ifndef RESQGRID_APP_H
#define RESQGRID_APP_H

#include <SFML/Graphics.hpp>
#include "Assets.h"
#include "Session.h"
#include "Camera.h"
#include "Effects.h"
#include "MapView.h"
#include "SidePanel.h"
#include "ControlBar.h"
#include "ScenarioPicker.h"

const int SCREEN_PICKER = 0;
const int SCREEN_MAP = 1;

class App {
public:
    // resqgrid_gui [file] [--test <steps|end> <shot.png>] [--select <robotId>]
    int run(int argc, char* argv[]);

private:
    sf::RenderWindow window;
    sf::View uiView;
    Assets assets;
    Session session;
    Camera camera;
    Effects fx;
    MapView map;
    SidePanel panel;
    ControlBar bar;
    ScenarioPicker picker;

    int screen = SCREEN_PICKER;
    bool playing = false;
    int speed = 1;                  // index into SPEEDS
    float stepTimer = 0.f;
    float animTime = 1.f;           // seconds since the last step
    float animLength = 0.35f;       // how long the movement between two steps takes
    bool smooth = true;
    float clock = 0.f;
    float fps = 60.f;
    bool showEnd = false;
    bool wasFinished = false;
    bool showLegend = true;
    float layoutMs = 0.f;
    float testZoom = 1.f;           // --zoom in test mode

    Selection selected;
    Selection hovered;
    bool mouseDown = false;
    bool dragging = false;
    sf::Vector2i pressPos;
    sf::Vector2i lastMouse;
    sf::FloatRect endButton[3];

    void openFile(const Str& path);
    void handleEvent(const sf::Event& event);
    void onClick(sf::Vector2i px);
    void onKey(sf::Keyboard::Key key);
    void pressButton(int id);
    void doStep(float length);
    void update(float dt);
    void draw();
    void resizeAreas();
    void fitMap();
    sf::FloatRect mapArea() const;
    sf::FloatRect panelArea() const;
    float animFraction() const;

    void drawToasts();
    void drawLegend();
    void drawTooltip();
    void drawEndOverlay();

    int runTest(const Str& file, const Str& target, const Str& shot, int robotId);
    bool saveScreenshot(const Str& path);
};

#endif // RESQGRID_APP_H
