// File:    src/ui/ControlBar.cpp
// Owner:   Rabia (GUI)
// Purpose: Drawing the top bar and finding the button under the mouse.
#include "ControlBar.h"
#include "Theme.h"
#include "UiDraw.h"

void ControlBar::layout() {
    float widths[BTN_COUNT] = { 96.f, 100.f, 104.f, 92.f, 46.f, 46.f, 46.f, 54.f, 86.f };
    float x = 10.f;
    for (int i = 0; i < BTN_COUNT; i++) {
        box[i] = sf::FloatRect({x, 9.f}, {widths[i], BAR_HEIGHT - 18.f});
        x += widths[i] + 6.f;
        if (i == BTN_STEP || i == BTN_SPEED + SPEED_COUNT - 1) {
            x += 14.f;                  // small gap between groups
        }
    }
}

int ControlBar::buttonAt(sf::Vector2f mouse) const {
    for (int i = 0; i < BTN_COUNT; i++) {
        if (box[i].contains(mouse)) {
            return i;
        }
    }
    return BTN_NONE;
}

void ControlBar::draw(sf::RenderWindow& window, const Assets& assets, const Session& s, bool playing,
                      int speedIndex, sf::Vector2f mouse, float fps) {
    float width = (float)window.getSize().x;
    sf::RectangleShape back({width, BAR_HEIGHT});
    back.setFillColor(PANEL_COLOR);
    window.draw(back);
    sf::RectangleShape line({width, 2.f});
    line.setPosition({0.f, BAR_HEIGHT - 2.f});
    line.setFillColor(PANEL_EDGE);
    window.draw(line);

    Str labels[BTN_COUNT] = { "Open", "Reset", "Play", "Step", "1x", "2x", "5x", "10x", "End" };
    int icons[BTN_COUNT] = { ICON_OPEN, ICON_RESET, ICON_PLAY, ICON_STEP, -1, -1, -1, -1, ICON_END };
    if (playing) {
        labels[BTN_PLAY] = "Pause";
        icons[BTN_PLAY] = ICON_PAUSE;
    }

    for (int i = 0; i < BTN_COUNT; i++) {
        bool active = (i == BTN_SPEED + speedIndex) || (i == BTN_PLAY && playing);
        sf::Color fill = BUTTON_COLOR;
        if (box[i].contains(mouse)) {
            fill = BUTTON_HOVER;
        }
        sf::Color edge = PANEL_EDGE;
        if (active) {
            edge = ACCENT;
        }
        drawBox(window, box[i], fill, edge);
        float x = box[i].position.x + 10.f;
        float midY = box[i].position.y + box[i].size.y / 2.f;
        if (icons[i] >= 0) {
            drawIcon(window, assets.icon[icons[i]], {x + 8.f, midY}, 16.f, TEXT_COLOR);
            x += 24.f;
        }
        sf::Color textColor = TEXT_COLOR;
        if (active) {
            textColor = ACCENT;
        }
        drawText(window, assets.title, labels[i], x, midY - 12.f, 18, textColor);
    }

    // the current time step: the last step whose results are on screen
    float x = box[BTN_END].position.x + box[BTN_END].size.x + 26.f;
    if (s.isLoaded()) {
        const World& w = s.world();
        int shown = w.currentTime - 1;
        Str status = "ready";
        if (s.isFinished()) {
            shown = w.currentTime;
            status = "finished";
        } else if (playing) {
            status = "playing " + to_string(SPEEDS[speedIndex]) + "/s";
        } else if (shown >= 0) {
            status = "paused";
        }
        Str timeText = "t = " + to_string(shown) + " / " + to_string(w.params.maxSteps);
        if (shown < 0) {
            timeText = "t = - / " + to_string(w.params.maxSteps);
        }
        float tw = drawText(window, assets.title, timeText, x, 10.f, 28, ACCENT);
        drawText(window, assets.mono, status, x + tw + 14.f, 8.f, 22, TEXT_COLOR);
        drawText(window, assets.mono, s.fileName, x + tw + 14.f, 26.f, 18, DIM_TEXT);
    }
    Str fpsText = to_string((int)(fps + 0.5f)) + " fps";
    if (width >= 1400.f) {
        drawText(window, assets.mono, fpsText, width - textWidth(assets.mono, fpsText, 18) - 12.f, 18.f, 18, DIM_TEXT);
    }
}
