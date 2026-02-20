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
    pixel_pos({ grid_pos.x * GRID_SIZE, grid_pos.y * GRID_SIZE })
{
    window.setFramerateLimit(144);

    if (!font.openFromFile("assets/fonts/FiraCode-Regular.ttf"))
        throw std::runtime_error("Failed to load font");

    if (!ImGui::SFML::Init(window))
        throw std::runtime_error("ImGui::SFML::Init failed");

    // basic wiring test setup with two gates
	auto g1 = std::make_unique<AndGate>(font);
	auto g2 = std::make_unique<AndGate>(font);

    g1->setPosition({ 400.f, 300.f });
    g2->setPosition({ 600.f, 300.f });

    g1->pins[0].state = true;
    g1->pins[1].state = true;

    Gate* g1_ptr = g1.get();
    Gate* g2_ptr = g2.get();

    gates.push_back(std::move(g1));
    gates.push_back(std::move(g2));

    auto wire = std::make_unique<Wire>();

    // g1 output → g2 input[0]
    wire->from = &g1_ptr->pins[2];  // output
    wire->to = &g2_ptr->pins[0];  // input

    wires.push_back(std::move(wire));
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
    grid_pos = to_grid(pixel);
    return v2f(grid_pos.x * GRID_SIZE, grid_pos.y * GRID_SIZE);
}

sf::VertexArray logic_sim::application::draw_grid()
{
    sf::VertexArray points(sf::PrimitiveType::Points);

    for (float x = 0; x <= WIDTH; x += GRID_SIZE)
        for (float y = 0; y <= HEIGHT; y += GRID_SIZE)
            points.append(sf::Vertex({ x, y }, sf::Color::Black));

    return points;
}

void logic_sim::application::add_gate(GateType type)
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
    v2f pixel = snap_to_grid({ WIDTH / 2.f, HEIGHT / 2.f });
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
        }
        else if (event->is<sf::Event::MouseButtonPressed>())
        {
            for (int i = gates.size() - 1; i >= 0; --i)
            {
				auto local = gates[i]->getInverseTransform().transformPoint(mpos);
                drag_offset = local;
                auto size = gates[i]->shape.getSize();
                float half_w = size.x / 2.f;
                float half_h = size.y / 2.f;

                if (!ImGui::GetIO().WantCaptureMouse &&
                    local.x >= -half_w && local.x <= half_w &&
                    local.y >= -half_h && local.y <= half_h)
                {
                    curr_gate = &(*gates[i]);
                    break;
                }
            }
        }
        else if (event->is<sf::Event::MouseButtonReleased>())
        {
            if (curr_gate != nullptr)
                curr_gate = nullptr;
        }
    }
}

void logic_sim::application::update_imgui_context()
{
    ImGui::Begin("Logic gates");
    if (ImGui::Button("AND"))
        add_gate(GateType::AND);
    if (ImGui::Button("NOT"))
        add_gate(GateType::NOT);
    if (ImGui::Button("OR"))
        add_gate(GateType::OR);
    if (ImGui::Button("XOR"))
        add_gate(GateType::XOR);

    ImGui::End();
}

void logic_sim::application::update(sf::Time dt)
{
    update_imgui_context();

    // evaluate all gates
    for (auto& g : gates)
        g->evaluate();

    // propagate wires
    for (auto& w : wires)
        if (w->from && w->to)
            w->to->state = w->from->state;

    if (curr_gate)
        curr_gate->setPosition(snap_to_grid(mpos - drag_offset));
}

void logic_sim::application::render()
{
    window.clear(sf::Color(82, 82, 82));
    window.draw(draw_grid());
    ImGui::SFML::Render(window);

    for (auto& gate : gates)
        window.draw(*gate);

    for (const auto& wire : wires)
        window.draw(*wire);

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