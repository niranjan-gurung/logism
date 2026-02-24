#pragma once

#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/System/Clock.hpp>
#include <SFML/Graphics/Font.hpp>

#include "gate.h"
#include "wire.h"
#include "gates.h"

#include <imgui-SFML.h>
#include <imgui.h>
#include <cstdint>

using u32 = std::uint32_t;
using v2u = sf::Vector2u;
using v2f = sf::Vector2f;
using v2i = sf::Vector2i;

static constexpr u32 WIDTH = 1280;
static constexpr u32 HEIGHT = 720;

namespace logic_sim
{
	static constexpr float GRID_SIZE = 20.f;

	class application
	{
	public:
		application();
		~application();

		void run();

	private:
		sf::RenderWindow window;
		sf::Clock clock;

		sf::Font font;

		v2f mpos;
		v2i grid_pos;
		v2f pixel_pos;
		v2f drag_offset;

		std::vector<std::unique_ptr<Gate>> gates;
		std::vector<std::unique_ptr<Wire>> wires;
		Gate* curr_gate;
		Gate* selected_gate;

		std::optional<GateType> dragging_gate;

		Pin* wire_start_pin;
		bool is_drawing_wire;
		bool pin_pressed;
		bool pin_dragging;
		v2f pin_press_pos;
		v2f wire_preview_pos;
		Pin input;

	private:
		v2i to_grid(sf::Vector2f pixel_pos);
		v2f snap_to_grid(v2f pixel);
		bool get_gate_bounds(Gate* gate);

		sf::VertexArray draw_grid();
		void add_gate(GateType type, v2f position);

		void handle_events();
		void update_imgui_context();
		void update(sf::Time dt);
		void render();
	};
}