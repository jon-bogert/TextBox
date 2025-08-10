#include "TextBox.h"

#include <SFML/Graphics.hpp>
#include <SFML/System.hpp>
#include <SFML/Window.hpp>

int main()
{
    sf::RenderWindow window(sf::VideoMode(1920, 1080), "SFML works!");
    
    sf::Font font;
    font.loadFromFile("C:\\Windows\\Fonts\\segoeui.ttf");

    TextBox tb;
    tb.SetFont(font);
    tb.SetCharacterSize(20.f);
    tb.SetSize({ 200, 300 });
    tb.SetPosition({ 100, 100 });
    tb.SetFillColor(sf::Color::White);
    tb.SetString("Lorem ipsum dolor sit amet, consectetur adipiscing elit,\nsed do eiusmod tempor incididunt ut labore et dolore magna aliqua.");

    while (window.isOpen())
    {
        sf::Event event;
        while (window.pollEvent(event))
        {
            if (event.type == sf::Event::Closed)
                window.close();

            tb.ProcessEvent(event);
        }

        tb.Update();

        window.clear();
        tb.DrawTo(window);
        window.display();
    }

    return 0;
}