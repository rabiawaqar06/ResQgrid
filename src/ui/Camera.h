// File:    src/ui/Camera.h
// Owner:   Rabia (GUI)
// Purpose: The map's view: which part of the world is shown in which part of
//          the window. Zoom with the wheel (around the mouse), pan by dragging,
//          fit to screen.
#ifndef RESQGRID_CAMERA_H
#define RESQGRID_CAMERA_H

#include <SFML/Graphics.hpp>

class Camera {
public:
    sf::View view;

    // the window rectangle (pixels) used by the map
    void setArea(sf::FloatRect pixels, sf::Vector2u windowSize);
    // show the whole map; `bottomPx` pixels at the bottom are kept free (legend)
    void fit(sf::Vector2f minPos, sf::Vector2f maxPos, float bottomPx);
    void zoomAt(sf::Vector2i pixel, float factor, const sf::RenderWindow& window);
    void panByPixels(sf::Vector2i delta);
    float pixelsPerUnit() const { return 1.f / unitsPerPixel; }
    sf::FloatRect visibleWorld() const;

private:
    sf::FloatRect areaPx;
    float unitsPerPixel = 1.f;
};

#endif // RESQGRID_CAMERA_H
