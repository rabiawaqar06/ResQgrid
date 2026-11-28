// File:    src/ui/App.cpp
// Owner:   Rabia (GUI)
// Purpose: Main loop, input, step timing and the overlays (toasts, legend,
//          tooltip, end screen).
#include "App.h"
#include "Theme.h"
#include "UiDraw.h"
#include <iostream>
#include <cstring>
#include <cstdlib>
#include <optional>

// ------------------------------------------------------------ start up

int App::run(int argc, char* argv[]) {
    Str exeDir = argv[0];
    size_t slash = exeDir.find_last_of("/\\");
    if (slash == Str::npos) {
        exeDir = ".";
    } else {
        exeDir = exeDir.substr(0, slash);
    }

    Str file = "";
    Str testTarget = "";
    Str testShot = "";
    int selectId = -1;
    unsigned width = 1600;
    unsigned height = 900;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--test") == 0 && i + 2 < argc) {
            testTarget = argv[i + 1];
            testShot = argv[i + 2];
            i += 2;
        } else if (strcmp(argv[i], "--select") == 0 && i + 1 < argc) {
            selectId = atoi(argv[i + 1]);
            i++;
        } else if (strcmp(argv[i], "--zoom") == 0 && i + 1 < argc) {
            testZoom = (float)atof(argv[i + 1]);
            i++;
        } else if (strcmp(argv[i], "--size") == 0 && i + 2 < argc) {
            width = (unsigned)atoi(argv[i + 1]);
            height = (unsigned)atoi(argv[i + 2]);
            i += 2;
        } else {
            file = argv[i];
        }
    }

    window.create(sf::VideoMode({1600u, 900u}), "ResQGrid - AI Rescue Robots");
    if (width != 1600 || height != 900) {
        window.setSize({width, height});    // same path as the user dragging the window edge
    }
    window.setFramerateLimit(60);
    if (!assets.load(exeDir)) {
        std::cerr << "GUI error: " << assets.error << "\n";
        return 1;
    }
    window.setIcon(assets.appIcon);
    picker.scan(exeDir);
    bar.layout();
    resizeAreas();

    if (testTarget != "") {
        return runTest(file, testTarget, testShot, selectId);
    }
    if (file != "") {
        openFile(file);
    }

    sf::Clock frameClock;
    while (window.isOpen()) {
        while (std::optional<sf::Event> event = window.pollEvent()) {
            handleEvent(*event);
        }
        float dt = frameClock.restart().asSeconds();
        update(dt);
        draw();
        window.display();
    }
    return 0;
}

void App::openFile(const Str& path) {
    sf::Clock timer;
    if (!session.load(path)) {
        picker.failedFile = path;       // the picker shows the loader's errors
        screen = SCREEN_PICKER;
        return;
    }
    layoutMs = timer.getElapsedTime().asSeconds() * 1000.f;
    screen = SCREEN_MAP;
    fx.clear();
    selected = Selection();
    hovered = Selection();
    playing = false;
    showEnd = false;
    wasFinished = false;
    animTime = 1.f;
    fitMap();
    window.setTitle("ResQGrid - " + path);
}

// ------------------------------------------------------------ areas

sf::FloatRect App::panelArea() const {
    float w = (float)window.getSize().x;
    float h = (float)window.getSize().y;
    float pw = PANEL_WIDTH;
    if (pw > w * 0.45f) {
        pw = w * 0.45f;
    }
    return sf::FloatRect({w - pw, BAR_HEIGHT}, {pw, h - BAR_HEIGHT});
}

sf::FloatRect App::mapArea() const {
    float w = (float)window.getSize().x;
    float h = (float)window.getSize().y;
    float mw = w - panelArea().size.x;
    if (mw < 50.f) {
        mw = 50.f;
    }
    float mh = h - BAR_HEIGHT;
    if (mh < 50.f) {
        mh = 50.f;
    }
    return sf::FloatRect({0.f, BAR_HEIGHT}, {mw, mh});
}

void App::resizeAreas() {
    sf::Vector2u size = window.getSize();
    uiView = sf::View(sf::FloatRect({0.f, 0.f}, {(float)size.x, (float)size.y}));
    camera.setArea(mapArea(), size);
}

// whole map on screen, above the legend when it is shown
void App::fitMap() {
    float legendSpace = 0.f;
    if (showLegend) {
        legendSpace = 180.f;
    }
    camera.fit(session.layout.minPos, session.layout.maxPos, legendSpace);
}

float App::animFraction() const {
    if (!smooth || animTime >= animLength) {
        return 1.f;
    }
    return animTime / animLength;
}

// ------------------------------------------------------------ input

void App::handleEvent(const sf::Event& event) {
    if (event.is<sf::Event::Closed>()) {
        window.close();
        return;
    }
    if (event.is<sf::Event::Resized>()) {
        resizeAreas();
        return;
    }
    if (const sf::Event::KeyPressed* key = event.getIf<sf::Event::KeyPressed>()) {
        onKey(key->code);
        return;
    }
    if (const sf::Event::MouseButtonPressed* press = event.getIf<sf::Event::MouseButtonPressed>()) {
        mouseDown = true;
        dragging = false;
        pressPos = press->position;
        lastMouse = press->position;
        return;
    }
    if (const sf::Event::MouseButtonReleased* release = event.getIf<sf::Event::MouseButtonReleased>()) {
        if (mouseDown && !dragging && release->button == sf::Mouse::Button::Left) {
            onClick(release->position);
        }
        mouseDown = false;
        dragging = false;
        return;
    }
    if (const sf::Event::MouseMoved* move = event.getIf<sf::Event::MouseMoved>()) {
        sf::Vector2f start((float)pressPos.x, (float)pressPos.y);
        if (mouseDown && screen == SCREEN_MAP && mapArea().contains(start) && !showEnd) {
            sf::Vector2i moved = move->position - pressPos;
            if (!dragging && moved.x * moved.x + moved.y * moved.y > 16) {
                dragging = true;        // more than 4 pixels: it's a drag, not a click
            }
            if (dragging) {
                camera.panByPixels(move->position - lastMouse);
            }
        }
        lastMouse = move->position;
        return;
    }
    if (const sf::Event::MouseWheelScrolled* wheel = event.getIf<sf::Event::MouseWheelScrolled>()) {
        sf::Vector2f p((float)wheel->position.x, (float)wheel->position.y);
        if (screen == SCREEN_MAP && mapArea().contains(p)) {
            if (wheel->delta > 0) {
                camera.zoomAt(wheel->position, 0.85f, window);
            } else {
                camera.zoomAt(wheel->position, 1.18f, window);
            }
        } else if (screen == SCREEN_MAP && panelArea().contains(p)) {
            if (wheel->delta > 0) {
                panel.scrollBy(3);
            } else {
                panel.scrollBy(-3);
            }
        }
    }
}

void App::onClick(sf::Vector2i px) {
    sf::Vector2f p((float)px.x, (float)px.y);
    if (screen == SCREEN_PICKER) {
        int i = picker.fileAt(p);
        if (i >= 0) {
            openFile(picker.files[i]);
        }
        return;
    }
    if (showEnd) {
        if (endButton[0].contains(p)) {
            pressButton(BTN_RESET);
        } else if (endButton[1].contains(p)) {
            pressButton(BTN_OPEN);
        } else if (endButton[2].contains(p)) {
            showEnd = false;
        }
        return;
    }
    int button = bar.buttonAt(p);
    if (button != BTN_NONE) {
        pressButton(button);
        return;
    }
    if (mapArea().contains(p)) {
        selected = map.pick(session, window.mapPixelToCoords(px, camera.view));
    }
}

void App::onKey(sf::Keyboard::Key key) {
    if (key == sf::Keyboard::Key::Escape) {
        if (showEnd) {
            showEnd = false;
        } else if (screen == SCREEN_PICKER && session.isLoaded()) {
            screen = SCREEN_MAP;
        } else {
            selected = Selection();
        }
        return;
    }
    if (screen != SCREEN_MAP) {
        return;
    }
    if (key == sf::Keyboard::Key::Space) {
        pressButton(BTN_PLAY);
    } else if (key == sf::Keyboard::Key::Right || key == sf::Keyboard::Key::S) {
        pressButton(BTN_STEP);
    } else if (key == sf::Keyboard::Key::Num1) {
        pressButton(BTN_SPEED);
    } else if (key == sf::Keyboard::Key::Num2) {
        pressButton(BTN_SPEED + 1);
    } else if (key == sf::Keyboard::Key::Num3) {
        pressButton(BTN_SPEED + 2);
    } else if (key == sf::Keyboard::Key::Num4) {
        pressButton(BTN_SPEED + 3);
    } else if (key == sf::Keyboard::Key::E) {
        pressButton(BTN_END);
    } else if (key == sf::Keyboard::Key::R) {
        pressButton(BTN_RESET);
    } else if (key == sf::Keyboard::Key::O) {
        pressButton(BTN_OPEN);
    } else if (key == sf::Keyboard::Key::F) {
        fitMap();
    } else if (key == sf::Keyboard::Key::L) {
        showLegend = !showLegend;
    } else if (key == sf::Keyboard::Key::M) {
        smooth = !smooth;
    }
}

void App::pressButton(int id) {
    if (id == BTN_OPEN) {
        screen = SCREEN_PICKER;
        playing = false;
        return;
    }
    if (!session.isLoaded()) {
        return;
    }
    if (id == BTN_RESET) {
        session.reset();
        fx.clear();
        selected = Selection();
        playing = false;
        showEnd = false;
        wasFinished = false;
        animTime = 1.f;
    } else if (id == BTN_PLAY) {
        if (!session.isFinished()) {
            playing = !playing;
            stepTimer = 0.f;
        }
    } else if (id == BTN_STEP) {
        playing = false;
        doStep(0.35f);
    } else if (id >= BTN_SPEED && id < BTN_SPEED + SPEED_COUNT) {
        speed = id - BTN_SPEED;
    } else if (id == BTN_END) {
        playing = false;
        session.runToEnd(fx);
        animTime = 1.f;
    }
}

void App::doStep(float length) {
    if (session.isFinished()) {
        return;
    }
    session.step(fx);
    animTime = 0.f;
    animLength = length;
}

// ------------------------------------------------------------ update and draw

void App::update(float dt) {
    clock += dt;
    if (dt > 0.f) {
        fps = fps * 0.95f + (1.f / dt) * 0.05f;
    }
    fx.update(dt);
    animTime += dt;
    if (screen != SCREEN_MAP || !session.isLoaded()) {
        return;
    }
    if (playing && !session.isFinished()) {
        float stepTime = 1.f / SPEEDS[speed];
        stepTimer += dt;
        if (stepTimer >= stepTime) {
            stepTimer -= stepTime;
            if (stepTimer > stepTime) {
                stepTimer = 0.f;        // never run more than one step per frame
            }
            doStep(stepTime);
        }
    }
    if (session.isFinished() && !wasFinished) {
        showEnd = true;                 // the run just ended: show the final statistics
        playing = false;
    }
    wasFinished = session.isFinished();

    sf::Vector2i mouse = sf::Mouse::getPosition(window);
    hovered = Selection();
    if (mapArea().contains(sf::Vector2f((float)mouse.x, (float)mouse.y)) && !dragging) {
        hovered = map.pick(session, window.mapPixelToCoords(mouse, camera.view));
    }
}

void App::draw() {
    window.clear(BG_COLOR);
    sf::Vector2i m = sf::Mouse::getPosition(window);
    sf::Vector2f mouse((float)m.x, (float)m.y);

    if (screen == SCREEN_PICKER || !session.isLoaded()) {
        window.setView(uiView);
        picker.draw(window, assets, session, mouse);
        return;
    }
    map.draw(window, session, assets, camera, fx, selected, hovered, animFraction(), clock);
    window.setView(uiView);
    map.drawLabels(window, session, assets, camera);
    drawToasts();
    if (showLegend) {
        drawLegend();
    }
    panel.draw(window, panelArea(), assets, session, selected);
    bar.draw(window, assets, session, playing, speed, mouse, fps);
    drawTooltip();
    if (showEnd) {
        drawEndOverlay();
    }
}

// ------------------------------------------------------------ overlays

// banners for this step's events, reroutes and releases (from the log)
void App::drawToasts() {
    sf::FloatRect area = mapArea();
    float y = area.position.y + 12.f;
    for (int i = fx.toasts.size() - 1; i >= 0; i--) {
        const Toast& t = fx.toasts[i];
        float alpha = 1.f;
        if (t.age > 3.f) {
            alpha = 4.f - t.age;        // fade during the last second
        }
        float w = textWidth(assets.mono, t.text, 22) + 24.f;
        sf::FloatRect box({area.position.x + area.size.x / 2.f - w / 2.f, y}, {w, 30.f});
        drawBox(window, box, withAlpha(sf::Color(22, 24, 36), alpha * 0.92f), withAlpha(t.color, alpha));
        drawText(window, assets.mono, t.text, box.position.x + 12.f, y + 1.f, 22, withAlpha(t.color, alpha));
        y += 36.f;
    }
}

void App::drawLegend() {
    sf::FloatRect area = mapArea();
    float x = area.position.x + 12.f;
    float y = area.position.y + area.size.y - 172.f;
    drawBox(window, sf::FloatRect({x, y}, {430.f, 162.f}), sf::Color(22, 24, 36, 225), PANEL_EDGE);
    x += 12.f;
    y += 8.f;
    drawText(window, assets.title, "LEGEND  (L to hide)", x, y, 16, ACCENT);
    y += 26.f;

    const Str names[6] = { "junction", "building", "hospital", "depot", "charger", "command" };
    for (int i = 0; i < 6; i++) {
        float cx = x + 12.f + (i % 3) * 136.f;
        float cy = y + 10.f + (i / 3) * 28.f;
        drawIcon(window, assets.location[i], {cx, cy}, 22.f, sf::Color::White);
        drawText(window, assets.mono, names[i], cx + 16.f, cy - 12.f, 18, TEXT_COLOR);
    }
    y += 62.f;
    for (int i = 0; i < 5; i++) {
        float cx = x + 12.f + i * 82.f;
        drawIcon(window, assets.robot[i], {cx, y + 8.f}, 22.f, sf::Color::White);
        drawText(window, assets.mono, toString((Capability)i).substr(0, 4), cx + 14.f, y - 4.f, 18,
                 capabilityColor((Capability)i));
    }
    y += 28.f;
    sf::VertexArray lines(sf::PrimitiveType::Triangles);
    addThickLine(lines, {x, y + 8.f}, {x + 34.f, y + 8.f}, 5.f, ROAD_LIGHT);
    addDashedLine(lines, {x + 106.f, y + 8.f}, {x + 140.f, y + 8.f}, 5.f, BLOCKED_COLOR, 8.f, 5.f);
    window.draw(lines);
    drawText(window, assets.mono, "open", x + 40.f, y - 4.f, 18, TEXT_COLOR);
    drawText(window, assets.mono, "blocked", x + 146.f, y - 4.f, 18, TEXT_COLOR);
    drawText(window, assets.mono, "urgency", x + 230.f, y - 4.f, 18, TEXT_COLOR);
    for (int u = 1; u <= 5; u++) {
        drawIcon(window, assets.request, {x + 290.f + u * 22.f, y + 8.f}, 18.f, urgencyColor(u));
    }
}

void App::drawTooltip() {
    if (hovered.kind == SEL_NONE || dragging) {
        return;
    }
    const World& w = session.world();
    Str line1 = "";
    Str line2 = "";
    sf::Color color = TEXT_COLOR;
    if (hovered.kind == SEL_ROBOT) {
        const Robot& r = w.robots[hovered.index];
        line1 = "Robot " + to_string(r.id) + "  " + toString(r.capability);
        line2 = toString(r.state) + "  battery " + to_string(r.battery) + "/" + to_string(r.maxBattery);
        if (r.assignedRequest != NO_INDEX) {
            line2 += "  request " + to_string(w.requests[r.assignedRequest].id);
        }
        color = capabilityColor(r.capability);
    } else if (hovered.kind == SEL_REQUEST) {
        const Request& q = w.requests[hovered.index];
        line1 = "Request " + to_string(q.id) + "  " + toString(q.category) + "  urgency " + to_string(q.urgency);
        line2 = toString(q.state) + "  at location " + to_string(w.env.locations[q.location].id);
        if (q.assignedRobot != NO_INDEX) {
            line2 += "  robot " + to_string(w.robots[q.assignedRobot].id);
        }
        color = urgencyColor(q.urgency);
    } else {
        const Location& place = w.env.locations[hovered.index];
        line1 = "Location " + to_string(place.id) + "  " + place.name;
        line2 = toString(place.type);
        if (place.type == LocationType::CHARGING) {
            if (place.stationOpen) {
                line2 += "  (station UP)";
            } else {
                line2 += "  (station DOWN)";
            }
        }
        color = locationColor(place.type);
    }
    sf::Vector2i m = sf::Mouse::getPosition(window);
    float width = textWidth(assets.mono, line1, 20);
    if (textWidth(assets.mono, line2, 20) > width) {
        width = textWidth(assets.mono, line2, 20);
    }
    float x = m.x + 18.f;
    float y = m.y + 16.f;
    if (x + width + 24.f > window.getSize().x) {
        x = m.x - width - 30.f;
    }
    drawBox(window, sf::FloatRect({x, y}, {width + 24.f, 50.f}), sf::Color(16, 18, 28, 240), color);
    drawText(window, assets.mono, line1, x + 12.f, y + 2.f, 20, color);
    drawText(window, assets.mono, line2, x + 12.f, y + 22.f, 20, TEXT_COLOR);
}

void App::drawEndOverlay() {
    const Statistics& st = session.sim().getStats();
    sf::Vector2u size = window.getSize();
    sf::RectangleShape shade({(float)size.x, (float)size.y});
    shade.setFillColor(sf::Color(10, 10, 20, 150));
    window.draw(shade);

    float w = 560.f;
    float h = 470.f;
    float x = size.x / 2.f - w / 2.f;
    float y = size.y / 2.f - h / 2.f;
    drawBox(window, sf::FloatRect({x, y}, {w, h}), PANEL_COLOR, ACCENT);
    for (int i = 0; i < 5; i++) {
        drawIcon(window, assets.robot[i], {x + 330.f + i * 42.f, y + 36.f}, 36.f, sf::Color::White);
    }
    drawText(window, assets.title, "RUN COMPLETE", x + 28.f, y + 18.f, 30, ACCENT);
    drawText(window, assets.mono, "finished at t=" + to_string(session.world().currentTime) + "  ("
             + to_string(st.stepsRun) + " steps)", x + 30.f, y + 60.f, 22, TEXT_COLOR);

    const int LINES = 12;
    Str labels[LINES] = { "completed", "failed", "  unreachable", "  not served", "average response",
                          "max response", "robot utilization %", "total distance", "battery used",
                          "conflicts / reassign.", "reroutes", "battery rejections" };
    Str values[LINES] = { to_string(st.completed), to_string(st.failed), to_string(st.failedUnreachable),
                          to_string(st.failedNotServed), oneDecimal(st.avgResponse), to_string(st.maxResponse),
                          oneDecimal(st.utilization), to_string(st.totalDistance), to_string(st.totalBatteryUsed),
                          to_string(st.conflicts) + " / " + to_string(st.reassignments), to_string(st.reroutes),
                          to_string(st.batteryRejections) };
    for (int i = 0; i < LINES; i++) {
        float ly = y + 98.f + i * 23.f;
        drawText(window, assets.mono, labels[i], x + 34.f, ly, 22, DIM_TEXT);
        sf::Color c = TEXT_COLOR;
        if (i == 0) {
            c = GOOD_COLOR;
        } else if (i == 1 && st.failed > 0) {
            c = BAD_COLOR;
        }
        drawText(window, assets.mono, values[i], x + 300.f, ly, 22, c);
    }

    const Str names[3] = { "Restart", "Load another", "View map" };
    sf::Vector2i m = sf::Mouse::getPosition(window);
    for (int i = 0; i < 3; i++) {
        endButton[i] = sf::FloatRect({x + 28.f + i * 172.f, y + h - 62.f}, {160.f, 42.f});
        sf::Color fill = BUTTON_COLOR;
        if (endButton[i].contains(sf::Vector2f((float)m.x, (float)m.y))) {
            fill = BUTTON_HOVER;
        }
        drawBox(window, endButton[i], fill, ACCENT);
        float tw = textWidth(assets.title, names[i], 18);
        drawText(window, assets.title, names[i], endButton[i].position.x + 80.f - tw / 2.f, endButton[i].position.y + 8.f, 18, TEXT_COLOR);
    }
}

// ------------------------------------------------------------ test mode

bool App::saveScreenshot(const Str& path) {
    sf::Texture shot;
    if (!shot.resize(window.getSize())) {
        return false;
    }
    shot.update(window);
    return shot.copyToImage().saveToFile(path);
}

// Loads `file`, runs to step `target` (or "end"), draws real frames, saves a
// screenshot and prints the numbers, so the GUI can be checked from a script.
int App::runTest(const Str& file, const Str& target, const Str& shot, int robotId) {
    openFile(file);
    if (!session.isLoaded()) {
        draw();
        bool saved = saveScreenshot(shot);
        window.display();
        std::cout << "GUI_TEST load_failed errors=" << session.loadMessages.size() << " screenshot=" << saved << "\n";
        return 2;
    }
    std::cout << "GUI_TEST loaded " << file << " layout_ms=" << (int)layoutMs << "\n";
    if (robotId >= 0) {
        int ri = NO_INDEX;
        if (session.world().robotIndex.find(robotId, ri)) {
            selected.kind = SEL_ROBOT;
            selected.index = ri;
        }
    }
    showLegend = true;
    if (testZoom != 1.f) {
        sf::FloatRect area = mapArea();
        sf::Vector2i middle((int)(area.position.x + area.size.x / 2.f), (int)(area.position.y + area.size.y / 2.f));
        camera.zoomAt(middle, 1.f / testZoom, window);
    }

    sf::Clock frameClock;
    sf::Clock workClock;
    float worstMs = 0.f;
    float worstWarm = 0.f;
    float totalMs = 0.f;
    int frames = 0;
    if (target == "end") {
        // play at 10 steps/s for 2.5 seconds of real frames to measure the frame time
        speed = SPEED_COUNT - 1;
        playing = true;
        while (frames < 150 && !session.isFinished()) {
            while (std::optional<sf::Event> event = window.pollEvent()) {
                if (event->is<sf::Event::Resized>()) {
                    resizeAreas();
                }
            }
            workClock.restart();
            update(frameClock.restart().asSeconds());
            draw();
            float ms = workClock.getElapsedTime().asSeconds() * 1000.f;
            window.display();
            totalMs += ms;
            if (ms > worstMs) {
                worstMs = ms;
            }
            if (frames >= 10 && ms > worstWarm) {
                worstWarm = ms;         // ignore the first frames (fonts build their glyphs)
            }
            frames++;
        }
        playing = false;
        session.runToEnd(fx);
    } else {
        int goal = atoi(target.c_str());
        while (session.world().currentTime <= goal && !session.isFinished()) {
            doStep(0.35f);
            if (session.world().currentTime <= goal) {
                fx.clear();             // only the goal step's effects stay on screen
            }
        }
    }
    // let the last step's movement finish; effects stay visible for a few seconds
    for (int i = 0; i < 30; i++) {
        while (std::optional<sf::Event> event = window.pollEvent()) {
            if (event->is<sf::Event::Resized>()) {
                resizeAreas();
            }
        }
        update(frameClock.restart().asSeconds());
        if (target != "end") {
            showEnd = false;
        }
        draw();
        window.display();
    }
    update(frameClock.restart().asSeconds());
    if (target != "end") {
        showEnd = false;
    }
    draw();
    bool saved = saveScreenshot(shot);
    window.display();

    const World& w = session.world();
    std::cout << "GUI_TEST t=" << w.currentTime << " finished=" << session.isFinished()
              << " screenshot=" << saved << "\n";
    if (frames > 0) {
        std::cout << "GUI_TEST frames=" << frames << " avg_frame_ms=" << oneDecimal(totalMs / frames)
                  << " worst_frame_ms=" << oneDecimal(worstMs)
                  << " worst_after_warmup_ms=" << oneDecimal(worstWarm) << "\n";
    }
    if (session.isFinished()) {
        session.sim().getStats().print(std::cout);
    }
    return 0;
}
