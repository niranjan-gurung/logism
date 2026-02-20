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
		sf::Vector2f start = from->parent->getTransform().transformPoint(from->shape.getPosition());
		sf::Vector2f end = to->parent->getTransform().transformPoint(to->shape.getPosition());
		
		sf::Vertex line[] =
		{
			sf::Vertex(start, from->state ? sf::Color::Red : sf::Color::Black),
			sf::Vertex(end,   from->state ? sf::Color::Red : sf::Color::Black)
		};
		target.draw(line, 2, sf::PrimitiveType::Lines);
	}
};