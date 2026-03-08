#pragma once

#include <SFML/Graphics/CircleShape.hpp>
#include <vector>

struct Gate;

enum class PinKind
{
	Input,
	Output
};

struct Pin
{
	PinKind kind = PinKind::Input;
	bool state = false;
	bool driven = false;
	Gate* parent = nullptr;
	sf::CircleShape shape;
	std::vector<Pin*> connections;
};