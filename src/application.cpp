#include "../include/application.h"

#include <SFML/Window/VideoMode.hpp>
#include <SFML/Graphics/Color.hpp>
#include <SFML/System/Time.hpp>
#include <SFML/Window/Event.hpp>
#include <SFML/Window/Mouse.hpp>
#include <SFML/Graphics/PrimitiveType.hpp>
#include <SFML/Graphics/Vertex.hpp>
#include <SFML/Graphics/VertexArray.hpp>

#include <stdexcept>
#include <cmath>
#include <memory>

logic_sim::application::application()
    : window(sf::VideoMode({ WIDTH, HEIGHT }), "Logic Sim"),
	mpos({}),
	grid_pos({ 0, 0 }),
    curr_gate(nullptr),
    curr_input(nullptr),
    selected_gate(nullptr),
	wire_start_pin(nullptr),
	is_drawing_wire(false),
    pin_pressed(false),
    pin_dragging(false),
    pixel_pos({ grid_pos.x * GRID_SIZE, grid_pos.y * GRID_SIZE })
{
    window.setFramerateLimit(144);

    if (!font.openFromFile("assets/fonts/FiraCode-Regular.ttf"))
        throw std::runtime_error("Failed to load font");

    if (!ImGui::SFML::Init(window))
        throw std::runtime_error("ImGui::SFML::Init failed");
}

v2i logic_sim::application::to_grid(v2f pixel_pos)
{
    return v2i(
        static_cast<int>(std::round(pixel_pos.x / GRID_SIZE)),
        static_cast<int>(std::round(pixel_pos.y / GRID_SIZE))
    );
}

v2f logic_sim::application::snap_to_grid(v2f pixel)
{
    auto g = to_grid(pixel);
    return v2f(g.x * GRID_SIZE, g.y * GRID_SIZE);
}

bool logic_sim::application::get_gate_bounds(Gate* gate)
{
    auto local = gate->getInverseTransform().transformPoint(mpos);
    auto size = gate->shape.getSize();
    float half_w = size.x / 2.f;
    float half_h = size.y / 2.f;

    return local.x >= -half_w && local.x <= half_w &&
           local.y >= -half_h && local.y <= half_h;
}

sf::VertexArray logic_sim::application::draw_grid()
{
    sf::VertexArray points(sf::PrimitiveType::Points);

    for (float x = 0; x <= WIDTH; x += GRID_SIZE)
        for (float y = 0; y <= HEIGHT; y += GRID_SIZE)
            points.append(sf::Vertex({ x, y }, sf::Color::Black));

    return points;
}

void logic_sim::application::add_gate(GateType type, v2f position)
{
    switch (type)
    {
	case GateType::AND:  
	    gates.emplace_back(std::make_unique<AndGate>(font));
        break;
    case GateType::NOT:
        gates.emplace_back(std::make_unique<NotGate>(font));
        break;
    case GateType::OR:
        gates.emplace_back(std::make_unique<OrGate>(font));
        break;
    case GateType::XOR:
        gates.emplace_back(std::make_unique<XorGate>(font));
        break;
    default:
        return;
    }
	Gate& gate = *gates.back();

    // default spawn position (center, snapped)
    v2f pixel = snap_to_grid(position);
    gate.setPosition(pixel);
}

void logic_sim::application::handle_events()
{
    while (const auto event = window.pollEvent()) 
    {
        ImGui::SFML::ProcessEvent(window, *event);

        if (event->is<sf::Event::Closed>())
        {
            window.close();
        }
        else if (event->is<sf::Event::MouseMoved>())
        {
            mpos = window.mapPixelToCoords(sf::Mouse::getPosition(window));

            // gate highlighting on hover
            for (auto& gate : gates)
            {
				bool hovering = get_gate_bounds(gate.get());
				gate->hovered = hovering;
            }

			if (is_drawing_wire)
                wire_preview_pos = mpos;

            for (auto& input : inputs)
            {
                auto local = input->getInverseTransform().transformPoint(mpos);
                float r = input->pin.shape.getRadius();
                input->hovered = (std::hypot(local.x, local.y) <= r);
            }

            // handle pin toggle vs wiring dragging from same standalone output pin
            if (pin_pressed)
            {
				float drag_dist = std::hypot(
                    mpos.x - pin_press_pos.x, 
                    mpos.y - pin_press_pos.y
                );

				constexpr float DRAG_THRESHOLD = 5.f;

				if (drag_dist > DRAG_THRESHOLD)
                    pin_dragging = true;
            }
        }
        else if (event->is<sf::Event::MouseButtonPressed>())
        {
            Gate* clicked_gate = nullptr;
            for (auto& gate : gates)
            {
                if (get_gate_bounds(gate.get()))
                {
                    clicked_gate = gate.get();
                    drag_offset = gate->getInverseTransform().transformPoint(mpos);
                    break;
                }
            }

            InputNode* clicked_input = nullptr;
            for (auto& input : inputs)
            {
                auto local = input->getInverseTransform().transformPoint(mpos);
                float r = input->pin.shape.getRadius();
                if (std::hypot(local.x, local.y) <= r)
                {
                    clicked_input = input.get();

                    pin_pressed = true;
                    pin_dragging = false;
                    pin_press_pos = mpos;
                    wire_start_pin = &clicked_input->pin;
                    is_drawing_wire = true;

                    drag_offset = local;
                    break;
                }
            }

            curr_input = clicked_input;
            if (curr_input)
                curr_input->dragging = true;

            // gate selection handling
            if (selected_gate)
				selected_gate->selected = false;

			selected_gate = clicked_gate;

            if (selected_gate)
				selected_gate->selected = true;

            // gate drag handling
			curr_gate = clicked_gate;

            if (curr_gate)
                curr_gate->dragging = true;
        }
        else if (event->is<sf::Event::MouseButtonReleased>())
        {
            mpos = window.mapPixelToCoords(sf::Mouse::getPosition(window));

            if (curr_gate)
            {
                curr_gate->dragging = false;
                curr_gate = nullptr;
            }

            if (curr_input)
            {
                curr_input->dragging = false;
                curr_input = nullptr;
            }

            if (dragging_gate_ui.has_value())
            {
                if (!ImGui::IsWindowHovered(ImGuiHoveredFlags_AnyWindow))
                    add_gate(*dragging_gate_ui, mpos);

                dragging_gate_ui.reset();
            }

            if (dragging_input_ui)
            {
                if (!ImGui::IsWindowHovered(ImGuiHoveredFlags_AnyWindow))
                {
					auto input = std::make_unique<InputNode>();
					input->setPosition(snap_to_grid(mpos));
					inputs.emplace_back(std::move(input));
                }
				dragging_input_ui = false;
            }

            if (is_drawing_wire)
            {
                bool connected = false;
                for (auto& gate : gates)
                {
                    for (auto& pin : gate->pins)
                    {
                        v2f worldPos = gate->getTransform().transformPoint(pin.shape.getPosition());
                        float radius = pin.shape.getRadius();

                        if (std::hypot(mpos.x - worldPos.x, mpos.y - worldPos.y) <= radius)
                        {
                            // invalid connection
                            if (wire_start_pin->kind == pin.kind) 
                                continue;

                            auto wire = std::make_unique<Wire>();
                            wire->from = wire_start_pin;
                            wire->to = &pin;

                            wire->from->connections.push_back(wire->to);
                            wire->to->connections.push_back(wire->from);
                            wires.emplace_back(std::move(wire));

                            connected = true;
                            break;
                        }
                    }

                    if (connected) 
                        break;
                }

                for (auto& input_node : inputs)
                {
                    auto& pin = input_node->pin;

                    v2f worldPos =
                        input_node->getTransform()
                        .transformPoint(pin.shape.getPosition());

                    float radius = pin.shape.getRadius();

                    if (std::hypot(mpos.x - worldPos.x,
                        mpos.y - worldPos.y) <= radius)
                    {
                        if (wire_start_pin->kind == pin.kind)
                            continue;

                        auto wire = std::make_unique<Wire>();
                        wire->from = wire_start_pin;
                        wire->to = &pin;

                        wire->from->connections.push_back(wire->to);
                        wire->to->connections.push_back(wire->from);

                        wires.emplace_back(std::move(wire));

						connected = true;
                        break;
                    }
                }

                if (connected)
                    break;

                if (pin_pressed && !pin_dragging && wire_start_pin)
                    wire_start_pin->state = !wire_start_pin->state;

                // reset wire states
				is_drawing_wire = false;
                pin_pressed = false;
                pin_dragging = false;
				wire_start_pin = nullptr;
                wire_preview_pos = {};
            }
        }
    }
}

void logic_sim::application::update_imgui_context()
{
    ImGui::Begin("Logic gates");

    auto gate_button = [&](const char* label, GateType type)
    {
        ImGui::Button(label);
        if (ImGui::IsItemActive() && ImGui::IsMouseDragging(ImGuiMouseButton_Left))
            dragging_gate_ui = type;
	};

	gate_button("AND", GateType::AND);
	gate_button("NOT", GateType::NOT);
	gate_button("OR", GateType::OR);
	gate_button("XOR", GateType::XOR);

    ImGui::Button("In");
    if (ImGui::IsItemActive() && ImGui::IsMouseDragging(ImGuiMouseButton_Left))
        dragging_input_ui = true;

    ImGui::End();
}

void logic_sim::application::update(sf::Time dt)
{
    update_imgui_context();

    // evaluate all gates
    for (auto& g : gates)
    {
        for (auto& pin : g->pins)
        {
            if (pin.kind == PinKind::Input)
            {
                bool new_state = false;
                bool is_driven = false;
                for (auto* other : pin.connections)
                {
                    is_driven = true;
                    new_state |= other->state; 
                }
                pin.state = new_state;
				pin.driven = is_driven;
            }
        }
        g->evaluate();
    }

    if (curr_gate)
        curr_gate->setPosition(snap_to_grid(mpos - drag_offset));

    if (curr_input)
		curr_input->setPosition(snap_to_grid(mpos - drag_offset));
}

void logic_sim::application::render()
{
    window.clear(sf::Color(45, 45, 45));
    window.draw(draw_grid());

    for (auto& gate : gates)
        window.draw(*gate);

    if (dragging_input_ui)
    {
        InputNode temp;
        temp.setPosition(snap_to_grid(mpos));

        // make it semi-transparent
        temp.pin.shape.setFillColor(sf::Color(255, 255, 255, 80));
        window.draw(temp);
    }

    if (dragging_gate_ui.has_value())
    {
        std::unique_ptr<Gate> temp;

        switch (*dragging_gate_ui)
        {
        case GateType::AND:  temp = std::make_unique<AndGate>(font); break;
        case GateType::NOT:  temp = std::make_unique<NotGate>(font); break;
        case GateType::OR:   temp = std::make_unique<OrGate>(font); break;
        case GateType::XOR:  temp = std::make_unique<XorGate>(font); break;
        default: break;
        }

        if (temp)
        {
            temp->setPosition(snap_to_grid(mpos));
            temp->shape.setFillColor(sf::Color(255, 255, 255, 80));
            window.draw(*temp);
        }
    }

    if (is_drawing_wire && wire_start_pin)
    {
        v2f start;
        if (wire_start_pin->parent)
        {
            start = wire_start_pin->parent->getTransform()
                .transformPoint(wire_start_pin->shape.getPosition());
        }
        else
        {
            // standalone InputNode
            // find the owning input node
            for (auto& input : inputs)
            {
                if (&input->pin == wire_start_pin)
                {
                    start = input->getTransform()
                        .transformPoint(wire_start_pin->shape.getPosition());
                    break;
                }
            }
        }

        sf::Vertex preview[] =
        {
            sf::Vertex(start, sf::Color::Yellow),
            sf::Vertex(wire_preview_pos, sf::Color::Yellow)
        };

		window.draw(preview, 2, sf::PrimitiveType::Lines);
    }

    for (const auto& wire : wires)
        window.draw(*wire);

	for (const auto& input : inputs)
		window.draw(*input);

    //window.draw(input.shape);
    
    ImGui::SFML::Render(window);
    window.display();
}

void logic_sim::application::run()
{
    while (window.isOpen())
    {
        handle_events();

        const sf::Time dt = clock.restart();
        ImGui::SFML::Update(window, dt);

        update(dt);
        render();
    }
}

logic_sim::application::~application()
{
    ImGui::SFML::Shutdown();
}