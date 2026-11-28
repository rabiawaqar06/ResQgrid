// File:    src/ui/Camera.cpp
// Owner:   Rabia (GUI)
// Purpose: Zoom, pan and fit for the map view.
#include "Camera.h"

void Camera::setArea(sf::FloatRect pixels, sf::Vector2u windowSize) {
    areaPx = pixels;
    float w = (float)windowSize.x;
    float h = (float)windowSize.y;
    view.setViewport(sf::FloatRect({pixels.position.x / w, pixels.position.y / h},
                                   {pixels.size.x / w, pixels.size.y / h}));
    view.setSize(pixels.size * unitsPerPixel);    // keep the same zoom
}

void Camera::fit(sf::Vector2f minPos, sf::Vector2f maxPos, float bottomPx) {
    sf::Vector2f size = maxPos - minPos + sf::Vector2f(160.f, 160.f);   // room for icons
    float usableHeight = areaPx.size.y - bottomPx;
    if (usableHeight < areaPx.size.y / 2.f) {
        usableHeight = areaPx.size.y / 2.f;
    }
    float upp = size.x / areaPx.size.x;
    if (size.y / usableHeight > upp) {
        upp = size.y / usableHeight;
    }
    unitsPerPixel = upp;
    view.setSize(areaPx.size * unitsPerPixel);
    // centre the map in the part above the free strip
    sf::Vector2f center = (minPos + maxPos) / 2.f;
    center.y += (areaPx.size.y - usableHeight) / 2.f * unitsPerPixel;
    view.setCenter(center);
}

void Camera::zoomAt(sf::Vector2i pixel, float factor, const sf::RenderWindow& window) {
    sf::Vector2f before = window.mapPixelToCoords(pixel, view);
    float upp = unitsPerPixel * factor;
    if (upp < 0.05f || upp > 60.f) {
        return;
    }
    unitsPerPixel = upp;
    view.setSize(areaPx.size * unitsPerPixel);
    sf::Vector2f after = window.mapPixelToCoords(pixel, view);
    view.move(before - after);                    // the point under the mouse stays put
}

void Camera::panByPixels(sf::Vector2i delta) {
    view.move(sf::Vector2f((float)-delta.x, (float)-delta.y) * unitsPerPixel);
}

sf::FloatRect Camera::visibleWorld() const {
    return sf::FloatRect(view.getCenter() - view.getSize() / 2.f, view.getSize());
}
