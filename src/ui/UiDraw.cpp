// File:    src/ui/UiDraw.cpp
// Owner:   Rabia (GUI)
// Purpose: Shared drawing helpers.
#include "UiDraw.h"
#include <cmath>

float drawText(sf::RenderTarget& target, const sf::Font& font, const Str& s, float x, float y,
               unsigned size, sf::Color color) {
    sf::Text text(font, s, size);
    text.setFillColor(color);
    text.setPosition({std::floor(x), std::floor(y)});   // whole pixels keep pixel fonts sharp
    target.draw(text);
    return text.getLocalBounds().size.x;
}

float textWidth(const sf::Font& font, const Str& s, unsigned size) {
    sf::Text text(font, s, size);
    return text.getLocalBounds().size.x;
}

void drawBox(sf::RenderTarget& target, sf::FloatRect r, sf::Color fill, sf::Color edge) {
    sf::RectangleShape box(r.size - sf::Vector2f(4.f, 4.f));
    box.setPosition(r.position + sf::Vector2f(2.f, 2.f));
    box.setFillColor(fill);
    box.setOutlineThickness(2.f);
    box.setOutlineColor(edge);
    target.draw(box);
}

void drawIcon(sf::RenderTarget& target, const sf::Texture& tex, sf::Vector2f center, float size, sf::Color tint) {
    sf::Sprite sprite(tex);
    sf::Vector2u ts = tex.getSize();
    sprite.setOrigin({ts.x / 2.f, ts.y / 2.f});
    float scale = size / ts.y;
    sprite.setScale({scale, scale});
    sprite.setPosition(center);
    sprite.setColor(tint);
    target.draw(sprite);
}

float length(sf::Vector2f v) {
    return std::sqrt(v.x * v.x + v.y * v.y);
}

sf::Vector2f lerp(sf::Vector2f a, sf::Vector2f b, float t) {
    return a + (b - a) * t;
}

static void addVertex(sf::VertexArray& va, sf::Vector2f p, sf::Color c) {
    sf::Vertex v;
    v.position = p;
    v.color = c;
    va.append(v);
}

void addThickLine(sf::VertexArray& va, sf::Vector2f a, sf::Vector2f b, float width, sf::Color color) {
    sf::Vector2f d = b - a;
    float len = length(d);
    if (len < 0.001f) {
        return;
    }
    // a rectangle around the segment: two triangles
    sf::Vector2f n(-d.y / len * width / 2.f, d.x / len * width / 2.f);
    addVertex(va, a + n, color);
    addVertex(va, b + n, color);
    addVertex(va, b - n, color);
    addVertex(va, a + n, color);
    addVertex(va, b - n, color);
    addVertex(va, a - n, color);
}

void addDashedLine(sf::VertexArray& va, sf::Vector2f a, sf::Vector2f b, float width, sf::Color color,
                   float dash, float gap) {
    float len = length(b - a);
    float pos = 0.f;
    while (pos < len) {
        float end = pos + dash;
        if (end > len) {
            end = len;
        }
        addThickLine(va, lerp(a, b, pos / len), lerp(a, b, end / len), width, color);
        pos = end + gap;
    }
}

void addSquare(sf::VertexArray& va, sf::Vector2f center, float size, sf::Color color) {
    float h = size / 2.f;
    addVertex(va, center + sf::Vector2f(-h, -h), color);
    addVertex(va, center + sf::Vector2f(h, -h), color);
    addVertex(va, center + sf::Vector2f(h, h), color);
    addVertex(va, center + sf::Vector2f(-h, -h), color);
    addVertex(va, center + sf::Vector2f(h, h), color);
    addVertex(va, center + sf::Vector2f(-h, h), color);
}

void drawRing(sf::RenderTarget& target, sf::Vector2f center, float radius, float thickness, sf::Color color) {
    sf::CircleShape ring(radius, 24);
    ring.setOrigin({radius, radius});
    ring.setPosition(center);
    ring.setFillColor(sf::Color::Transparent);
    ring.setOutlineThickness(thickness);
    ring.setOutlineColor(color);
    target.draw(ring);
}
