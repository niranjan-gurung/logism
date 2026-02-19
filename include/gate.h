#pragma once

#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/CircleShape.hpp>
#include <SFML/Graphics/Text.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/RenderStates.hpp>
#include <array>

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
		this->shape.setSize({ 60.f, 40.f });
		this->shape.setOrigin({
			this->shape.getSize().x / 2.f,
			this->shape.getSize().y / 2.f
		});

		// text setup:
		// size, fill, name, origin
		this->text.setCharacterSize(15);
		this->text.setFillColor(sf::Color::White);
		this->text.setString(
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
		pins[0].setPosition({ -30.f, -10.f });
		pins[1].setPosition({ -30.f,  10.f });
		pins[2].setPosition({ 30.f,   0.f });
	}

	GateType type;
	sf::RectangleShape shape;
	sf::Text text;
	std::array<sf::CircleShape, 3> pins;

	virtual void draw(sf::RenderTarget& target, sf::RenderStates states) const override
	{
		states.transform *= getTransform();
		target.draw(shape, states);
		
		for (const auto& pin : pins)
			target.draw(pin, states);
		
		target.draw(text, states);
	}
};