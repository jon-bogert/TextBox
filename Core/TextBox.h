#pragma once

#include <SFML/Graphics.hpp>

#include <string>
#include <sstream>
#include <vector>

#include <cmath>

/* TODO
- Delete & Ctrl+Delete
- Undo/Redo
- Up/Down Arrows
- Make `ComputeLines` private
- Cut/Copy/Paste
*/

class TextBox
{
public:
	void SetFont(const sf::Font& font) { m_fontRef = &font; m_textGraphic.setFont(font); Recompute(); }
	void SetCharacterSize(const int size)
	{
		m_characterSize = size;
		m_textGraphic.setCharacterSize(size);
		m_cursor.setSize({ (float)size * 0.075f, (float)size });
		Recompute();
	}
	void SetString(const std::string& str) { m_content = str; m_cursorIndex = m_content.length(); Recompute();}
	void SetFillColor(const sf::Color& color) { m_textGraphic.setColor(color); }
	void SetSelectColor(const sf::Color& color) { m_selectionColor = color; }
	void DisableHeightOverride(const bool disableHeightOverride) { m_disableHeightOverride = disableHeightOverride; Recompute(); }

	void SetSize(const sf::Vector2f& size) { m_setDimensions = m_dimensionsOverride = size; Recompute();}
	void SetPosition(const sf::Vector2f& pos) { m_textGraphic.setPosition(pos); }

	void ProcessEvent(const sf::Event& winEvent)
	{
		if (winEvent.type == sf::Event::TextEntered
			&& !sf::Keyboard::isKeyPressed(sf::Keyboard::LControl)
			&& !sf::Keyboard::isKeyPressed(sf::Keyboard::RControl))
		{
			if (!m_isActive)
				return;

			ResetCursor();

			if (winEvent.text.unicode == 8)
			{ // Backspace
				if (m_cursorIndex > 0)
				{
					--m_cursorIndex;
					m_content.erase(m_cursorIndex, 1);
					ComputeLines();
				}
			}
			else if (winEvent.text.unicode == 13)
			{ // Enter

				if (m_cursorIndex == m_content.length()) // Cursor at end?
					m_content.push_back('\n');
				else
					m_content.insert(m_cursorIndex, 1, '\n');

				m_cursorIndex++;
				ComputeLines();
			}
			else if (winEvent.text.unicode >= 32)
			{ // Printable characters

				if (m_cursorIndex == m_content.length()) // Cursor at end?
					m_content.push_back(static_cast<char>(winEvent.text.unicode));
				else
					m_content.insert(m_cursorIndex, 1, static_cast<char>(winEvent.text.unicode));

				m_cursorIndex++;
				ComputeLines();
			}
		}
		else if (winEvent.type == sf::Event::KeyPressed)
		{
			if (!m_isActive)
				return;

			if (sf::Keyboard::isKeyPressed(sf::Keyboard::LControl) || sf::Keyboard::isKeyPressed(sf::Keyboard::RControl))
			{
				if (winEvent.key.code == sf::Keyboard::Backspace)
				{
					--m_cursorIndex;
					size_t count = 1;
					while (m_cursorIndex > 0 && m_content[m_cursorIndex - 1] != '\n' && m_content[m_cursorIndex - 1] != ' ')
					{
						--m_cursorIndex;
						++count;
					}
					m_content.erase(m_cursorIndex, count);
					ComputeLines();
				}
				if (winEvent.key.code == sf::Keyboard::A)
				{
					m_currentSelection.start = 0;
					m_currentSelection.end = m_cursorIndex = m_content.size();
					ResetCursor();
					ComputeSelectionVisual();
				}
				if (winEvent.key.code == sf::Keyboard::Left && m_cursorIndex > 0)
				{
					bool shiftPressed = sf::Keyboard::isKeyPressed(sf::Keyboard::LShift) || sf::Keyboard::isKeyPressed(sf::Keyboard::RShift);
					--m_cursorIndex;
					int targetOffset = -1;
					if (m_currentSelection.end > m_currentSelection.start)
						targetOffset = 0;

					while (m_cursorIndex > 0 && m_content[m_cursorIndex + targetOffset] != '\n' && m_content[m_cursorIndex + targetOffset] != ' ')
						--m_cursorIndex;
					m_currentSelection.end = m_cursorIndex;
					if (!sf::Keyboard::isKeyPressed(sf::Keyboard::LShift) && !sf::Keyboard::isKeyPressed(sf::Keyboard::RShift))
						m_currentSelection.start = m_cursorIndex;
					
					ComputeSelectionVisual();
					ResetCursor();
				}
				else if (winEvent.key.code == sf::Keyboard::Right && m_cursorIndex < m_content.size())
				{
					bool shiftPressed = sf::Keyboard::isKeyPressed(sf::Keyboard::LShift) || sf::Keyboard::isKeyPressed(sf::Keyboard::RShift);
					++m_cursorIndex;
					int targetOffset = -1;
					if (m_currentSelection.end > m_currentSelection.start)
						targetOffset = 0;

					while (m_cursorIndex < m_content.size() && m_content[m_cursorIndex + targetOffset] != '\n' && m_content[m_cursorIndex + targetOffset] != ' ')
						++m_cursorIndex;
					m_currentSelection.end = m_cursorIndex;
					if (!shiftPressed)
						m_currentSelection.start = m_cursorIndex;

					ComputeSelectionVisual();
					ResetCursor();
				}
			}
			else
			{
				if (winEvent.key.code == sf::Keyboard::Left && m_cursorIndex > 0)
				{
					m_currentSelection.end = --m_cursorIndex;
					if (!sf::Keyboard::isKeyPressed(sf::Keyboard::LShift) && !sf::Keyboard::isKeyPressed(sf::Keyboard::RShift))
						m_currentSelection.start = m_cursorIndex;

					ComputeSelectionVisual();
					ResetCursor();
				}
				else if (winEvent.key.code == sf::Keyboard::Right && m_cursorIndex < m_content.size())
				{
					m_currentSelection.end = ++m_cursorIndex;
					if (!sf::Keyboard::isKeyPressed(sf::Keyboard::LShift) && !sf::Keyboard::isKeyPressed(sf::Keyboard::RShift))
						m_currentSelection.start = m_cursorIndex;
					
					ComputeSelectionVisual();
					ResetCursor();
				}
				else if (winEvent.key.code == sf::Keyboard::Up || winEvent.key.code == sf::Keyboard::Down)
				{
					// TODO - Implement vertical movement
				}
			}
		}
		else if (winEvent.type == sf::Event::MouseButtonPressed)
		{
			sf::Vector2f mousePos = { (float)winEvent.mouseButton.x, (float)winEvent.mouseButton.y };

			if (mousePos.x < m_textGraphic.getPosition().x
				|| mousePos.x > m_textGraphic.getPosition().x + m_dimensionsOverride.x
				|| mousePos.y < m_textGraphic.getPosition().y
				|| mousePos.y > m_textGraphic.getPosition().y + m_dimensionsOverride.y)
			{
				m_isActive = false;
				return;
			}

			m_isActive = true;
			m_mouseIsDown = true;
			m_cursorIndex = m_currentSelection.start = m_currentSelection.end = FindClosestIndex(mousePos);
			ResetCursor();
			ComputeSelectionVisual();
		}
		else if (winEvent.type == sf::Event::MouseMoved)
		{
			if (!m_isActive || !m_mouseIsDown)
				return;

			sf::Vector2f mousePos = { (float)winEvent.mouseMove.x, (float)winEvent.mouseMove.y };
			size_t newIndex = FindClosestIndex(mousePos);

			if (newIndex != m_currentSelection.end)
			{
				m_cursorIndex = m_currentSelection.end = newIndex;
				ResetCursor();
				ComputeSelectionVisual();
			}
		}
		else if (winEvent.type == sf::Event::MouseButtonReleased)
		{
			if (!m_isActive)
				return;

			m_mouseIsDown = false;
			sf::Vector2f mousePos = { (float)winEvent.mouseButton.x, (float)winEvent.mouseButton.y };
		}
	}

	void Update()
	{
		if (m_doCompute)
		{
			m_doCompute = false;
			ComputeLines();
		}

		if (!m_isActive)
			return;

		sf::Vector2f cursorPos = m_textGraphic.findCharacterPos(m_cursorIndex);
		cursorPos.y += m_characterSize * k_cursorOffsetFactor;
		m_cursor.setPosition(cursorPos);

		if (m_cursorClock.getElapsedTime().asSeconds() >= k_cursorFlashTime)
		{
			m_showCursor = !m_showCursor;
			m_cursorClock.restart();
		}
	}

	void DrawTo(sf::RenderTarget& target)
	{
		target.draw(m_textGraphic);

		if (!m_isActive)
			return;

		if (m_showSelection)
		{
			for (sf::RectangleShape& rect : m_selectionVisual)
				target.draw(rect);
		}

		if (m_showCursor)
			target.draw(m_cursor);
	}

private:
	std::vector<std::string> StrSplit(const std::string& str, char delim)
	{
		std::vector<std::string> result;
		size_t last = 0;

		for (size_t i = 0; i < str.length(); ++i)
		{
			if (str[i] != delim)
				continue;

			result.push_back(str.substr(last, i - last));
			last = i + 1;
		}

		result.push_back(str.substr(last, str.length() - last));

		return result;
	}

	void Recompute()
	{
		m_doCompute = true;
	}

	void ComputeLines()
	{
		m_lineBreaks.clear();

		size_t index = 0;

		sf::Text tmpText("", *m_fontRef, m_characterSize);
		m_textGraphic.setString("");
		std::string tmpStr;

		std::vector<std::string> lines = StrSplit(m_content, '\n');

		for (const std::string& line : lines)
		{
			tmpStr.clear();
			tmpText.setString(tmpStr);
			size_t wordCount = 0;

			std::vector<std::string> words = StrSplit(line, ' ');

			for (const std::string& word : words)
			{
				std::string testStr = (tmpStr.empty()) ? word : tmpStr	+ " " + word;
				tmpText.setString(testStr);
				if (tmpText.getLocalBounds().width + tmpText.getLocalBounds().left > m_dimensionsOverride.x)
				{
					if (wordCount == 0)
						continue;

					std::string textContent = (m_textGraphic.getString().isEmpty()) ? tmpStr : m_textGraphic.getString() + "\n" + tmpStr;
					m_textGraphic.setString(textContent);
					tmpStr = word;
					tmpText.setString(tmpStr); // TODO - single word overflow test
				}
				else
				{
					tmpStr = testStr;
				}

				index += word.length() + 1;
				++wordCount;
			}

			std::string textContent = m_textGraphic.getString();
			if (!textContent.empty())
				textContent.push_back('\n');

			textContent += tmpStr;
			m_textGraphic.setString(textContent);

			if (!m_disableHeightOverride)
			{
				float height = m_textGraphic.getLocalBounds().height + m_textGraphic.getLocalBounds().top;
				m_dimensionsOverride.y = (height > m_setDimensions.y) ? height : m_setDimensions.y;
			}
		}
	}

	void ComputeSelectionVisual()
	{
		if (m_currentSelection.start == m_currentSelection.end)
		{
			m_showSelection = false;
			return;
		}

		m_showSelection = true;
		// Get min and max values based on orientation of the selection
		bool isForwards = m_currentSelection.start < m_currentSelection.end;
		size_t min = (isForwards) ? m_currentSelection.start : m_currentSelection.end;
		size_t max = (isForwards) ? m_currentSelection.end : m_currentSelection.start;

		const std::string& m_graphicStr = m_textGraphic.getString();

		// Find all new lines
		std::vector<size_t> newlines;
		for (size_t i = min; i < max; ++i)
		{
			if (m_graphicStr[i] != '\n')
				continue;

			newlines.push_back(i);
		}

		// Create all selection graphics required
		m_selectionVisual.resize(newlines.size() + 1);

		// Assign lengths of each graphic
		for (size_t i = 0; i < m_selectionVisual.size(); ++i)
		{
			size_t leftIndex = (i == 0) ? min : newlines[i - 1] + 1;
			size_t rightIndex = (i == m_selectionVisual.size() - 1) ? max : newlines[i];

			sf::Vector2f leftPos = m_textGraphic.findCharacterPos(leftIndex);
			sf::Vector2f rightPos = m_textGraphic.findCharacterPos(rightIndex);

			if (i != m_selectionVisual.size() - 1) // Add extra space to indicate newline character selected
				rightPos.x += m_characterSize * k_cursorOffsetFactor;

			m_selectionVisual[i].setSize({ rightPos.x - leftPos.x, (float)m_characterSize });
			m_selectionVisual[i].setPosition({ leftPos.x, leftPos.y + m_characterSize * k_cursorOffsetFactor });

			m_selectionVisual[i].setFillColor(m_selectionColor);
		}
	}

	size_t FindClosestIndex(const sf::Vector2f& mousePos)
	{
		size_t closestIndex = 0;
		float closestXDist = FLT_MAX;
		float closestYDist = FLT_MAX;

		for (size_t i = 0; i <= m_content.length(); ++i) // Yes, we do want to test the end with `>=`
		{
			sf::Vector2f pos = m_textGraphic.findCharacterPos(i);
			pos.y += m_characterSize * 0.5f;

			float dy = std::fabsf(mousePos.y - pos.y);

			if (dy > closestYDist)
				continue;

			if (dy != closestYDist)
			{
				closestXDist = FLT_MAX;
				closestYDist = dy;
			}

			float dx = std::fabsf(mousePos.x - pos.x);
			
			if (dx > closestXDist)
				continue;

			closestIndex = i;
			closestXDist = dx;
		}
		ResetCursor();
		return closestIndex;
	}

	void ResetCursor()
	{
		m_showCursor = true;
		m_cursorClock.restart();
	}

private:
	struct SelectRange
	{
		size_t start;
		size_t end;
	};

	bool m_isActive = false;

	std::string m_content;
	int m_characterSize = 12.f;
	sf::Vector2f m_dimensionsOverride;
	sf::Vector2f m_setDimensions;
	std::vector<size_t> m_lineBreaks;
	size_t m_cursorIndex = 0;
	bool m_doCompute = false;
	bool m_disableHeightOverride = false;

	const sf::Font* m_fontRef;
	sf::Text m_textGraphic;

	sf::RectangleShape m_cursor;
	bool m_showCursor = true;
	sf::Clock m_cursorClock;
	float k_cursorFlashTime = 0.5f;
	float k_cursorOffsetFactor = 0.25f; // Multiplied by m_characterSize;

	bool m_mouseIsDown = false;
	bool m_showSelection = false;
	std::vector<sf::RectangleShape> m_selectionVisual;
	SelectRange m_currentSelection{};
	sf::Color m_selectionColor = { 0, 255, 255, 127 };

};