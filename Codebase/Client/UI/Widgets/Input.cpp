#include "pch.h"
#include "Input.h"

void Input::scale()
{
}

void Input::draw()
{
}

void Input::update()
{
}

void Input::processInput()
{
	if (m_inputing)
	{
		int in = IO::get()->checkKeyPress();

		if (in >= 48 && in <= 90)
			m_inputString.append(1, char(in));
		else if (in >= 187 && in <= 190)
			m_inputString.append(1, char(in - 144));
		else if (in == 32)
			m_inputString.append(" ");
		else if (IO::get()->keyPressed(DirectX::Keyboard::Back))
			m_inputString.erase(m_inputString.size() - 1);

		m_inputButton->setText(SimpleFilesystem::str2wstr(m_inputString));
	}
}

Input::Input(GridPosition, std::wstring label) noexcept
{

}

bool Input::checkMouseClick()
{
	if (m_inputButton->checkMouseClick() || (IO::get()->keyPressed(DirectX::Keyboard::Enter) && m_inputing))
	{
		m_inputing = !m_inputing;
		m_inputString = "";

		if (m_inputing)
			m_inputButton->setButtonColor(Color(0xffff00, 1.0f), Color(0x999900, 1.0f), Color(0x444400, 1.0f));
		else
			m_inputButton->setButtonColor(Color(0x6b3e75, 0.0f), Color(0x6b3e75, 1.0f), Color(0x45293f, 1.0f));
	}
}
