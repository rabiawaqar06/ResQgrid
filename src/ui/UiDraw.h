// File:    src/ui/UiDraw.h
// Owner:   Rabia (GUI)
// Purpose: Small drawing helpers shared by every screen: text, boxes, icons,
//          thick and dashed lines (built from triangles so they can be wide).
#ifndef RESQGRID_UI_DRAW_H
#define RESQGRID_UI_DRAW_H

#include <SFML/Graphics.hpp>
#include "../core/Types.h"

// draw text with its top-left corner at (x, y); returns the text width
float drawText(sf::RenderTarget& target, const sf::Font& font, const Str& s, float x, float y,
               unsigned size, sf::Color color);
float textWidth(const sf::Font& font, const Str& s, unsigned size);

void drawBox(sf::RenderTarget& target, sf::FloatRect r, sf::Color fill, sf::Color edge);

// a pixel sprite centred on `center`, `size` units tall
void drawIcon(sf::RenderTarget& target, const sf::Texture& tex, sf::Vector2f center, float size, sf::Color tint);

void addThickLine(sf::VertexArray& va, sf::Vector2f a, sf::Vector2f b, float width, sf::Color color);
void addDashedLine(sf::VertexArray& va, sf::Vector2f a, sf::Vector2f b, float width, sf::Color color,
                   float dash, float gap);
void addSquare(sf::VertexArray& va, sf::Vector2f center, float size, sf::Color color);
void drawRing(sf::RenderTarget& target, sf::Vector2f center, float radius, float thickness, sf::Color color);

float length(sf::Vector2f v);
sf::Vector2f lerp(sf::Vector2f a, sf::Vector2f b, float t);

#endif // RESQGRID_UI_DRAW_H
