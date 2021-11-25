#include "pch.h"
#include "Input.h"

void Input::turnOffMessageRender()
{
	this->m_renderError = false;
	this->m_renderWarning = false;
}

void Input::drawMouseCaret()
{
	float pointX = IO::get()->getMouseCoordinates().x - this->m_input.getAbsolutePositon().m_left;
	float pointY = IO::get()->getMouseCoordinates().y - this->m_input.getAbsolutePositon().m_top;
	BOOL isTrailingHit = false;
	BOOL isInside = false;
	DWRITE_HIT_TEST_METRICS hitTestMetrics;

	this->m_input.getTextLayout()->HitTestPoint(
		pointX,
		pointY,
		OUT & isTrailingHit,
		OUT & isInside,
		OUT & hitTestMetrics
	);


	float caretX, caretY;
	// Map text position index to caret coordinate and hit-test rectangle.
	this->m_input.getTextLayout()->HitTestTextPosition(
		hitTestMetrics.textPosition,
		isTrailingHit,
		OUT & caretX,
		OUT & caretY,
		OUT & hitTestMetrics
	);

	// Respect user settings.
	DWORD caretWidth = 1;
	SystemParametersInfo(SPI_GETCARETWIDTH, 0, OUT & caretWidth, 0);
	DWORD halfCaretWidth = caretWidth / 2u;

	float layoutOriginX = this->m_input.getAbsolutePositon().m_left;
	float layoutOriginY = this->m_input.getAbsolutePositon().m_top;

	// Draw a thin rectangle.
	D2D1_RECT_F caretRect = D2D1::RectF(
		layoutOriginX + caretX - halfCaretWidth,
		layoutOriginY + hitTestMetrics.top,
		layoutOriginX + caretX + (caretWidth - halfCaretWidth),
		layoutOriginY + hitTestMetrics.top + hitTestMetrics.height
	);

	this->setBrush(this->m_inputColor.m_color, this->m_inputColor.m_opacity);
	Graphics::getInstance()->get2DdeviceContext()->FillRectangle(&caretRect, this->m_brush.Get());
}

void Input::scale()
{
	// Will be done later
}

void Input::draw()
{
	// Render input
	this->m_inputField.draw();
	this->m_input.draw();

	if(this->m_typing)
	{
		this->drawMouseCaret();
	}

	// Render label
	this->setBrush(this->m_labelBackgroundColor.m_color, this->m_labelBackgroundColor.m_opacity);
	Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_labelBackground, this->m_brush.Get());
	this->m_label.draw();

	// Render error message if there is one
	if(this->m_renderError)
	{
		this->setBrush(this->m_errorBackgroundColor.m_color, this->m_errorBackgroundColor.m_opacity);
		Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_bottomBackground, this->m_brush.Get());
		this->m_message.draw();
	}
	// Otherwise render warning if there is one
	else if (this->m_renderWarning)
	{
		this->setBrush(this->m_warningBackgroundColor.m_color, this->m_warningBackgroundColor.m_opacity);
		Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_bottomBackground, this->m_brush.Get());
		this->m_message.draw();
	}
	// If there is neither, render feedback based on mouse and input
	else
	{
		if (this->m_typing || this->m_inputField.checkMouseHover())
		{
			this->setBrush(this->m_feedbackColor.getHoverColor().m_color, this->m_feedbackColor.getHoverColor().m_opacity);
		}
		else
		{
			this->setBrush(this->m_feedbackColor.getBaseColor().m_color, this->m_feedbackColor.getBaseColor().m_opacity);
		}
		Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_bottomBackground, this->m_brush.Get());
	}
}

void Input::update()
{
	//TODO: before pull request
}

void Input::updateCaret(float dt)
{
}

void Input::processMouseInput()
{
	if(this->m_typing)
	{
		// player is already allowed to type and they clicked somewhere, process the new cadet position
	}
	else
	{
		//Player wants to type, prepare for input
		if (this->m_input.getText() == this->m_label.getText())
		{
			this->m_displayedInput = L"";
			this->m_input.setText(L"");
		}
		this->m_input.setColor(this->m_inputColor);
		this->m_typing = true;
	}
}

void Input::processInput()
{
	int in = IO::get()->checkKeyPress();

	if (IO::get()->keyPressed(DirectX::Keyboard::Back) && this->m_displayedInput.size() > 0)
	{
		this->turnOffMessageRender();
		this->m_displayedInput.erase(this->m_displayedInput.size() - 1);
	}
	else if (this->m_displayedInput.length() > this->m_inputLimit)
	{
		this->setWarning(L"max characters reached");
	}
	else if (in >= 48 && in <= 90)
	{
		this->turnOffMessageRender();
		this->m_displayedInput.append(1, char(in));
	}
	else if (in >= 187 && in <= 190)
	{
		this->turnOffMessageRender();
		this->m_displayedInput.append(1, char(in - 144));
	}
	else if (in == 32)
	{
		this->turnOffMessageRender();
		this->m_displayedInput.append(L" ");
	}

	//TODO: add logic here to make sure input does not overflow over the UI
	//TODO: add logic here to make sure you can hold down the backspace to delete multiple characters (with some timer)
	//TODO: add logic to make sure you can hold down any key to add multiple of it (with some timer)
	//TODO: make so it can handle small characters as well

	this->m_input.setText(this->m_displayedInput);
}

Input::Input(GridPosition position, std::wstring label) noexcept
{
	// Set position of the objects
	this->m_gridPosition = position;
	this->m_inputField = PlainSquare(this->m_gridPosition);
	this->m_input = Text(this->m_gridPosition);

	this->m_input.setAbsolutePosition(
		this->m_inputField.getAbsolutePositon().m_left + this->m_textPadding,
		this->m_inputField.getAbsolutePositon().m_right - this->m_textPadding,
		this->m_inputField.getAbsolutePositon().m_top + this->m_textPadding,
		this->m_inputField.getAbsolutePositon().m_bottom - this->m_textPadding);

	this->m_labelBackground = D2D1::RectF(
		this->m_inputField.getAbsolutePositon().m_left,
		this->m_inputField.getAbsolutePositon().m_top - this->m_labelBarHeight,
		this->m_inputField.getAbsolutePositon().m_right,
		this->m_inputField.getAbsolutePositon().m_top);
	
	this->m_label.setAbsolutePosition(
		this->m_labelBackground.left + this->m_textPadding,
		this->m_labelBackground.right,
		this->m_labelBackground.top,
		this->m_labelBackground.bottom);

	this->m_bottomBackground = D2D1::RectF(
		this->m_inputField.getAbsolutePositon().m_left,
		this->m_inputField.getAbsolutePositon().m_bottom,
		this->m_inputField.getAbsolutePositon().m_right,
		this->m_inputField.getAbsolutePositon().m_bottom + this->m_labelBarHeight);

	this->m_message.setAbsolutePosition(
		this->m_inputField.getAbsolutePositon().m_left + this->m_textPadding,
		this->m_inputField.getAbsolutePositon().m_right,
		this->m_inputField.getAbsolutePositon().m_bottom + this->m_bottomBarHeight,
		this->m_inputField.getAbsolutePositon().m_bottom + this->m_bottomBarHeight + this->m_labelBarHeight);


	// Create and set formats
	std::shared_ptr<TextFormat> labelFormat = std::make_shared<TextFormat>(L"Blogger Sans", 15.0f);
	std::shared_ptr<TextFormat> inputFormat = std::make_shared<TextFormat>(L"Blogger Sans", 25.0f);
	std::shared_ptr<TextFormat> errorFormat = std::make_shared<TextFormat>(L"Blogger Sans", 10.0f);
	labelFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	inputFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	errorFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);

	this->m_label.setFormat(labelFormat);
	this->m_input.setFormat(inputFormat);
	this->m_message.setFormat(errorFormat);

	this->m_label.setText(label);
	this->m_input.setText(label);
	this->m_message.setText(L"Error: ");

	// Set color
	this->m_inputField.setColor(WidgetColor(Color(0x2e222f, 0.8f), Color(0x2e222f, 0.8f), Color(0x2e222f, 0.8f)));
	this->m_inputField.setOutlineColor(WidgetColor(Color(0x9babb2, 1.0f), Color(0xffffff, 1.0f), Color(0xffffff, 1.0f)));
	//this->m_inputField.setOutlineRender(true);

	this->m_inputColor = Color(0xffffff, 1.0f);
	this->m_emptyInputColor = Color(0x625565, 1.0f);
	this->m_labelBackgroundColor = Color(0x6b3e75, 1.0f);
	this->m_errorBackgroundColor = Color(0xae2334, 1.0f);
	this->m_warningBackgroundColor = Color(0xf79617, 1.0f);
	this->m_feedbackColor = WidgetColor(Color(0x9babb2, 1.0f), Color(0xffffff, 1.0f), Color(0xffffff, 1.0f));

	this->m_label.setColor(this->m_inputColor);
	this->m_input.setColor(this->m_emptyInputColor);
	this->m_message.setColor(this->m_inputColor);
}

std::wstring Input::getInput()
{
	return this->m_displayedInput;
}

// Returns true whenever some type of input has been saved
bool Input::checkInput(float dt)
{
	bool finishTyping = false;

	// Player wants to interact with the field, process thier mouse input
	if (m_inputField.checkMouseClick()) {
		this->processMouseInput();
	}

	// If player is already allowed to type, process thier input
	if (this->m_typing)
	{
		// Player finished typing by pressing enter, save and return thier input
		if (IO::get()->keyPressed(DirectX::Keyboard::Enter))
		{
			this->turnOffMessageRender();
			this->m_typing = false;

			// If player left the string empty, set it to the label text as place holder
			if (this->m_displayedInput.empty())
			{
				this->m_input.setColor(this->m_emptyInputColor);
				this->m_input.setText(this->m_label.getText());
			}
			else
			{
				this->m_input.setColor(this->m_inputColor);
			}
			finishTyping = true;
		}
		// Player was not done with thier input, process it 
		else
		{
			this->processInput();
			this->updateCaret(dt);
		}
	}
	return finishTyping;
}

// If you want to return and display a warning why the input could not be processed this function is needed
void Input::setWarning(std::wstring warning)
{
	this->m_message.setText(L"Warning: " + warning);
	this->m_renderWarning = true;
}

// If you want to return and display an error why the input could not be processed this function is needed
void Input::setError(std::wstring error)
{
	this->m_message.setText(L"Error: " + error);
	this->m_renderError = true;
}
