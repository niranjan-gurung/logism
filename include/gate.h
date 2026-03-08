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

struct GateDefinition
{
	int input_count;
	int output_count;
};

using GateDef = std::unordered_map<GateType, GateDefinition>;
using Rect = sf::RectangleShape;
using Circle = sf::CircleShape;
using Colour = sf::Color;
using v2f = sf::Vector2f;

struct Gate : public sf::Drawable, public sf::Transformable
{	
	Gate(GateType type, const sf::Font& font)
		: type(type),
		text(font)
	{
		// shape setup:
		// size and origin
		shape.setSize({ 80.f, 40.f });
		shape.setOrigin(shape.getSize() / 2.f);

		// color based on type
		switch (this->type)
		{
		case GateType::AND:  shape.setFillColor({ 52, 137, 186 }); break;
		case GateType::NOT:  shape.setFillColor({ 181, 45, 45 }); break;
		case GateType::OR:   shape.setFillColor({ 53,208,49 }); break;
		case GateType::NAND: shape.setFillColor({ 52, 143, 50 }); break;
		case GateType::XOR:  shape.setFillColor({ 199, 117, 42 }); break;
		default:			 shape.setFillColor(sf::Color::White); break;
		}

		// text setup:
		// size, fill, name, origin
		text.setCharacterSize(20);
		text.setFillColor(sf::Color::White);
		text.setString(get_type_to_string(type));

		auto bounds = text.getLocalBounds();
		text.setOrigin({
			bounds.position.x + bounds.size.x / 2.f,
			bounds.position.y + bounds.size.y / 2.f
		});
		text.setPosition({ 0.f, 0.f });
	
		// pins setup:
		const auto& def = gate_defs().at(type);
		int total_pins = def.input_count + def.output_count;
		pins.resize(total_pins);

		constexpr float left_x = -40.f;
		constexpr float right_x = 40.f;
		constexpr float spacing = 20.f;
		constexpr float pin_radius = 8.f;

		float start_y = -((def.input_count - 1) * spacing) / 2.f;

		for (int i = 0; i < def.input_count; i++)
		{
			pins[i].parent = this;
			pins[i].kind = PinKind::Input;
			pins[i].shape.setRadius(pin_radius);
			pins[i].shape.setOrigin({ pin_radius, pin_radius });
			pins[i].shape.setFillColor(sf::Color::Black);
			pins[i].shape.setPosition({ left_x, start_y + i * spacing });
		}

		for (int i = 0; i < def.output_count; i++)
		{
			int index = def.input_count + i;
			pins[index].parent = this;
			pins[index].kind = PinKind::Output;
			pins[index].shape.setRadius(pin_radius);
			pins[index].shape.setOrigin({ pin_radius, pin_radius });
			pins[index].shape.setFillColor(sf::Color::Black);
			pins[index].shape.setPosition({ right_x, 0.f });
		}
	}

	virtual ~Gate() = default;

	GateType type;
	Rect shape;
	sf::Text text;
	std::vector<Pin> pins;

	bool hovered = false;
	bool dragging = false;
	bool selected = false;

	// handle logic of each gate
	virtual void evaluate() = 0;

	virtual void draw(sf::RenderTarget& target, sf::RenderStates states) const override
	{
		states.transform = getTransform();

		constexpr float highlight_padding = 8.f;
		Rect body = shape;

		if (hovered || dragging || selected)
		{
			Rect selection_box;
			selection_box.setSize(
				shape.getSize() + 
				v2f(
					highlight_padding * 2, 
					highlight_padding * 2
				));

			selection_box.setOrigin(selection_box.getSize() / 2.f);
			selection_box.setPosition({ 0.f, 0.f });
			if (dragging)
				selection_box.setFillColor(Colour(255, 255, 255, 90));
			else if (selected)
				selection_box.setFillColor(Colour(255, 255, 255, 40));
			else if (hovered)
				selection_box.setFillColor(Colour(255, 255, 255, 40));

			target.draw(selection_box, states);
		}
		
		// draw pins first, needs to appear under main gate shape
		for (const auto& pin : pins)
		{
			Circle pin_shape = pin.shape;
			pin_shape.setFillColor(pin.state ? Colour::Red : Colour::Black);
			target.draw(pin_shape, states);
		}
		
		target.draw(body, states);
		target.draw(text, states);
	}

	static const GateDef& gate_defs()
	{
		static const GateDef defs = {
			{ GateType::AND,  { 2, 1 } },
			{ GateType::OR,   { 2, 1 } },
			{ GateType::XOR,  { 2, 1 } },
			{ GateType::NAND, { 2, 1 } },
			{ GateType::NOT,  { 1, 1 } }
		};
		return defs;
	}

protected:
	Pin& input(int i) { return pins[i]; }
	Pin& output(int i) { return pins[gate_defs().at(type).input_count + i]; }

private:
	static std::string get_type_to_string(GateType type)
	{
		switch (type)
		{
		case GateType::AND:  return "AND";
		case GateType::OR:   return "OR";
		case GateType::NOT:  return "NOT";
		case GateType::XOR:  return "XOR";
		case GateType::NAND: return "NAND";
		case GateType::NOR:  return "NOR";
		case GateType::XNOR: return "XNOR";
		default:             return "";
		}
	}
	
	Colour tint(Colour c, int amount) const
	{
		c.r = std::min(255, c.r + amount);
		c.g = std::min(255, c.g + amount);
		c.b = std::min(255, c.b + amount);
		return c;
	}
};