#pragma once

#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/RenderStates.hpp>
#include <SFML/Graphics/PrimitiveType.hpp>
#include <SFML/Graphics/Vertex.hpp>
#include "pin.h"

struct Wire : public sf::Drawable
{
	Wire() = default;

	Pin* to = nullptr;
	Pin* from = nullptr;

	virtual void draw(sf::RenderTarget& target, sf::RenderStates states) const override
	{
		if (!from || !to) return;

		sf::Vector2f start;
		sf::Vector2f end;
		
		// if parent != null -> pin is part of gate,
		// else its a standalone pin
		if (from->parent)
			 start = from->parent->getTransform().transformPoint(from->shape.getPosition());
		else
			start = from->shape.getPosition();

		if (to->parent)
			end = to->parent->getTransform().transformPoint(to->shape.getPosition());
		else
			end = to->shape.getPosition();
		
		sf::Vector2f delta = end - start;
		float length = std::sqrt(delta.x * delta.x + delta.y * delta.y);
		float thickness = 2.f;

		sf::RectangleShape line({ length, thickness });
		line.setOrigin({ 0.f, thickness / 2.f });
		line.setPosition(start);
		line.setRotation(sf::radians(std::atan2(delta.y, delta.x)));
		line.setFillColor(from->state ? sf::Color::Yellow : sf::Color::White);

		target.draw(line);
	}
};