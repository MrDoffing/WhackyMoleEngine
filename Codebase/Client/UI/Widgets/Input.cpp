#include "pch.h"
#include "Input.h"

void Input::scale()
{
	// Will be done later
}

void Input::draw()
{
	this->m_inputField.draw();
	this->m_input.draw();
}

void Input::update()
{
	//TODO: before pull request
}

void Input::processInput()
{
	if (this->m_typing)
	{
		int in = IO::get()->checkKeyPress();

		if (in >= 48 && in <= 90)
			this->m_displayedInput.append(1, char(in));
		else if (in >= 187 && in <= 190)
			this->m_displayedInput.append(1, char(in - 144));
		else if (in == 32)
			this->m_displayedInput.append(L" ");
		else if (IO::get()->keyPressed(DirectX::Keyboard::Back))
			this->m_displayedInput.erase(this->m_displayedInput.size() - 1);

		//TODO: add logic here to make sure input does not overflow over the UI
		//TODO: add logic here to make sure you can hold down the backspace to delete multiple characters (with some timer)
		//TODO: add logic to make sure you can hold down any key to add multiple of it (with some timer)
		//TODO: make so it can handle small characters as well

		this->m_input.setText(this->m_displayedInput);
	}
}

Input::Input(GridPosition position, std::wstring label) noexcept
{
	this->m_gridPosition = position;
	m_inputField = PlainSquare(this->m_gridPosition);
	m_inputField.setColor(0x2e222f);
	m_inputField.setRoundness(0.0f);

	this->m_input = Text(this->m_gridPosition);
}

std::wstring Input::getInput()
{
	return this->m_displayedInput;
}

// Returns true whenever some type of input has been saved
bool Input::checkInput(float dt)
{
	this->processInput();

	// Player now wants to type in the field, how do we handle it?
	if (m_inputField.checkMouseClick()) {
		m_inputField.setColor(0x444400);
		this->m_typing = true;

		//Clear input field
		this->m_displayedInput = L"";
		this->m_input.setText(this->m_displayedInput);
	}

	// Player finished typing, save strings and store them
	if (IO::get()->keyPressed(DirectX::Keyboard::Enter) && this->m_typing) 
	{
		this->m_typing = false;
		m_inputField.setColor(0x6b3e75);

		//if (this->m_displayedInput.empty())
		//{
		//	this->m_displayedInput = this->m_label;
		//	this->m_savedInput = L"";
		//}
		//else {
		//	this->m_savedInput = this->m_displayedInput;
		//}
		return true;
	}
	return false;

	//if (this->checkInput() || (IO::get()->keyPressed(DirectX::Keyboard::Enter) && m_inputing))
	//{
	//	m_inputing = !m_inputing;
	//	m_inputString = "";

	//	if (m_inputing)
	//		m_inputButton->setButtonColor(Color(0xffff00, 1.0f), Color(0x999900, 1.0f), Color(0x444400, 1.0f));
	//	else
	//		m_inputButton->setButtonColor(Color(0x6b3e75, 0.0f), Color(0x6b3e75, 1.0f), Color(0x45293f, 1.0f));
	//}
}
