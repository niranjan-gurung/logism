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
	PinKind kind;
	bool state = false;
	Gate* parent = nullptr;
	sf::CircleShape shape;
	std::vector<Pin*> connections;
};