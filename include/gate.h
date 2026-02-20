#pragma once

#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/Text.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/RenderStates.hpp>
#include <array>

#include "pin.h"

enum class GateType
{
	AND,
	OR,
	NOT,
	XOR,
	NAND,
	NOR,
	XNOR
};

struct Gate : public sf::Drawable, public sf::Transformable
{	
	Gate(GateType type, const sf::Font& font)
		: type(type),
		text(font)
	{
		// shape setup:
		// size and origin
		shape.setSize({ 80.f, 40.f });
		shape.setOrigin({
			shape.getSize().x / 2.f,
			shape.getSize().y / 2.f
		});

		// color based on type
		switch (this->type)
		{
		case GateType::AND:  shape.setFillColor({ 39,165,236 }); break;
		case GateType::NOT:  shape.setFillColor({ 216,40,40 }); break;
		case GateType::OR:   shape.setFillColor({ 53,208,49 }); break;
		case GateType::NAND: shape.setFillColor({ 152,53,231 }); break;
		case GateType::XOR:  shape.setFillColor({ 236,136,43 }); break;
		}

		// text setup:
		// size, fill, name, origin
		text.setCharacterSize(15);
		text.setFillColor(sf::Color::White);
		text.setString(
			type == GateType::AND ? "AND" :
			type == GateType::NOT ? "NOT" :
			type == GateType::OR ? "OR" :
			type == GateType::NAND ? "NAND" :
			type == GateType::XOR ? "XOR" : ""
		);
		auto bounds = text.getLocalBounds();
		text.setOrigin({
			bounds.position.x + bounds.size.x / 2.f,
			bounds.position.y + bounds.size.y / 2.f
		});
	
		// pins setup:
		for (auto& pin : pins)
		{
			pin.parent = this;
			pin.shape.setRadius(5.f);
			pin.shape.setOrigin({ 5.f, 5.f });
			pin.shape.setFillColor(sf::Color::Black);
		}

		// pin I/O
		pins[0].kind = PinKind::Input;
		pins[1].kind = PinKind::Input;
		pins[2].kind = PinKind::Output;

		// pin starting position
		pins[0].shape.setPosition({ -40.f, -10.f });
		pins[1].shape.setPosition({ -40.f,  10.f });
		pins[2].shape.setPosition({ 40.f,   0.f });
	}

	virtual ~Gate() = default;

	GateType type;
	sf::RectangleShape shape;
	sf::Text text;
	std::array<Pin, 3> pins;

	// handle logic of each gate
	virtual void evaluate() = 0;

	virtual void draw(sf::RenderTarget& target, sf::RenderStates states) const override
	{
		states.transform = getTransform();
		target.draw(shape, states);
		
		for (const auto& pin : pins)
		{
			sf::CircleShape shape = pin.shape;

			// only output needs to signal its state
			if (pin.kind == PinKind::Output)
				shape.setFillColor(pin.state ? sf::Color::Red
					: sf::Color::Black);
			target.draw(shape, states);
		}
		
		target.draw(text, states);
	}
};