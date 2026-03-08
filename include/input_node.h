#pragma once

#include "pin.h"

struct InputNode : public sf::Drawable, public sf::Transformable
{
	Pin pin;

	bool hovered = false;
	bool dragging = false;
	bool selected = false;

	InputNode()
	{
		pin.kind = PinKind::Output;
		pin.parent = nullptr;
		pin.shape.setRadius(20.f);
		auto r = pin.shape.getRadius();
		pin.shape.setOrigin({ r, r });
		pin.shape.setFillColor(sf::Color::Black);
		pin.shape.setPosition({ 50.f, 250.f });
	}

	void draw(sf::RenderTarget& target, sf::RenderStates states) const override
	{
		states.transform = getTransform();

		sf::CircleShape body = pin.shape;
		body.setFillColor(pin.state ? sf::Color::Red : sf::Color::Black);

		target.draw(body, states);
	}
};