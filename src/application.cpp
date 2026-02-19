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

logic_sim::application::application()
    : window(sf::VideoMode({ WIDTH, HEIGHT }), "Logic Sim"),
	mpos({}),
	grid_pos({ 0, 0 }),
    gates({}),
    dragging(nullptr),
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
    grid_pos = to_grid(pixel);
    return v2f(grid_pos.x * GRID_SIZE, grid_pos.y * GRID_SIZE);
}

sf::VertexArray logic_sim::application::draw_grid()
{
    sf::VertexArray points(sf::PrimitiveType::Points);

    for (float x = 0; x <= WIDTH; x += GRID_SIZE)
        for (float y = 0; y <= HEIGHT; y += GRID_SIZE)
            points.append(sf::Vertex({ x, y }, sf::Color(70, 70, 70)));

    return points;
}

void logic_sim::application::add_gate(GateType type)
{
	gates.emplace_back(type, font);
	Gate& gate = gates.back();

    // color based on type
    switch (type)
    {
    case GateType::AND:  gate.shape.setFillColor({ 39,165,236 }); break;
    case GateType::NOT:  gate.shape.setFillColor({ 216,40,40 }); break;
    case GateType::OR:   gate.shape.setFillColor({ 53,208,49 }); break;
    case GateType::NAND: gate.shape.setFillColor({ 152,53,231 }); break;
    case GateType::XOR:  gate.shape.setFillColor({ 236,136,43 }); break;
    }

    // default spawn position (center, snapped)
    v2i grid(
        static_cast<int>(WIDTH / (2.f * GRID_SIZE)),
        static_cast<int>(HEIGHT / (2.f * GRID_SIZE))
    );
    v2f pixel = { grid.x * GRID_SIZE, grid.y * GRID_SIZE };
    gate.setPosition(pixel);

    // setup pins
    for (auto& pin : gate.pins)
    {
        pin.setRadius(5.f);
        pin.setOrigin({ 5.f, 5.f });
        pin.setFillColor(sf::Color::White);
    }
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
				auto local = gates[i].getInverseTransform().transformPoint(mpos);
                drag_offset = local;
                auto size = gates[i].shape.getSize();
                float half_w = size.x / 2.f;
                float half_h = size.y / 2.f;

                if (!ImGui::GetIO().WantCaptureMouse &&
                    local.x >= -half_w && local.x <= half_w &&
                    local.y >= -half_h && local.y <= half_h)
                {
					dragging = &gates[i];
                    break;
                }
            }
        }
        else if (event->is<sf::Event::MouseButtonReleased>())
        {
            if (dragging != nullptr)
                dragging = nullptr;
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

    ImGui::End();
}

void logic_sim::application::update(sf::Time dt)
{
    update_imgui_context();

    if (dragging)
        dragging->setPosition(snap_to_grid(mpos - drag_offset));
}

void logic_sim::application::render()
{
    window.clear(sf::Color::Black);
    window.draw(draw_grid());
    ImGui::SFML::Render(window);

    for (auto& gate : gates)
        window.draw(gate);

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