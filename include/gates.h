#pragma once

#include "gate.h"

struct AndGate : public Gate
{
	AndGate(const sf::Font& font) 
		: Gate(GateType::AND, font) {}

	void evaluate() override
	{
		output(0).state = input(0).state && input(1).state;
	}
};

struct NotGate : public Gate
{
	NotGate(const sf::Font& font) 
		: Gate(GateType::NOT, font) {}

	void evaluate() override
	{
		if (!input(0).driven || !input(0).state)
		{
			output(0).state = false;
			return;
		}
		output(0).state = !input(0).state;
	}
};

struct OrGate : public Gate
{
	OrGate(const sf::Font& font) 
		: Gate(GateType::OR, font) {}

	void evaluate() override
	{
		output(0).state = input(0).state || input(1).state;
	}
};

struct XorGate : public Gate
{
	XorGate(const sf::Font& font) 
		: Gate(GateType::XOR, font) {}

	void evaluate() override
	{
		output(0).state = input(0).state != input(1).state;
	}
};