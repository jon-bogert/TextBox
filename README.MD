# Text Bov - Readme

## Description
Multiline text box for [SFML](https://www.sfml-dev.org/). Supports text editing with placeable cursor, cursor movement with arrow keys (including Shift + Arrow keys), Multiline highlighting via cursor and arrow keys.

## Usage
```cpp
#include "TextBox.h"

#include <SFML/Graphics.hpp>
#include <SFML/System.hpp>
#include <SFML/Window.hpp>

int main()
{
    // SFML Window
    sf::RenderWindow window(sf::VideoMode(1920, 1080), "SFML works!");
    
    // Load the font we want to use
    sf::Font font;
    font.loadFromFile("C:\\Windows\\Fonts\\segoeui.ttf");

    // Initialize Text Box
    TextBox tb;
    tb.SetFont(font);
    tb.SetCharacterSize(20.f);
    tb.SetSize({ 200, 300 });
    tb.SetPosition({ 100, 100 });
    tb.SetFillColor(sf::Color::White);
    tb.SetString("Lorem ipsum dolor sit amet, consectetur adipiscing elit,\nsed do eiusmod tempor incididunt ut labore et dolore magna aliqua.");

    // Application loop
    while (window.isOpen())
    {
        // SFML standard event loop
        sf::Event event;
        while (window.pollEvent(event))
        {
            if (event.type == sf::Event::Closed)
                window.close();

            tb.ProcessEvent(event); // Call `TextBox::ProcessEvent` in SFML's event loop
        }

        tb.Update(); // Call `TextBox::Update` after event loop

        window.clear();
        tb.DrawTo(window); // Draw to your `sf::RenderTarget`
        window.display();
    }

    return 0;
}
```

## Requirements
- [SFML](https://www.sfml-dev.org/) is required for this library. MSVC static libraries are provided in this repository.
- "Segoe UI" font is required for the `Main.cpp` example (it comes with Windows, so you should have it).

## Repository
This repository uses the [premake5](https://premake.github.io/) build system. Run `generate-vs2022.bat` to generate a Visual Studio 2022 solution.