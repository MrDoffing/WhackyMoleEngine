#include "pch.h"
#include "Input.h"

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
		Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_errorBackground, this->m_brush.Get());
		this->m_errorMessage.draw();
	}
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
		Graphics::getInstance()->get2DdeviceContext()->FillRectangle(this->m_errorBackground, this->m_brush.Get());
	}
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

	this->m_errorBackground = D2D1::RectF(
		this->m_inputField.getAbsolutePositon().m_left,
		this->m_inputField.getAbsolutePositon().m_bottom,
		this->m_inputField.getAbsolutePositon().m_right,
		this->m_inputField.getAbsolutePositon().m_bottom + this->m_labelBarHeight);

	this->m_errorMessage.setAbsolutePosition(
		this->m_inputField.getAbsolutePositon().m_left + this->m_textPadding,
		this->m_inputField.getAbsolutePositon().m_right,
		this->m_inputField.getAbsolutePositon().m_bottom + this->m_errorBarHeight,
		this->m_inputField.getAbsolutePositon().m_bottom + this->m_errorBarHeight + this->m_labelBarHeight);


	// Create and set formats
	std::shared_ptr<TextFormat> labelFormat = std::make_shared<TextFormat>(L"Luckiest Guy", 15.0f);
	std::shared_ptr<TextFormat> inputFormat = std::make_shared<TextFormat>(L"Blogger Sans", 25.0f);
	std::shared_ptr<TextFormat> errorFormat = std::make_shared<TextFormat>(L"Blogger Sans", 10.0f);
	labelFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	inputFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	errorFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);

	this->m_label.setFormat(labelFormat);
	this->m_input.setFormat(inputFormat);
	this->m_errorMessage.setFormat(errorFormat);

	this->m_label.setText(label);
	this->m_input.setText(label);
	this->m_errorMessage.setText(L"Error: ");

	// Set color
	this->m_inputField.setColor(WidgetColor(Color(0x2e222f, 0.8f), Color(0x2e222f, 0.8f), Color(0x2e222f, 0.8f)));
	this->m_inputField.setOutlineColor(WidgetColor(Color(0x9babb2, 1.0f), Color(0xffffff, 1.0f), Color(0xffffff, 1.0f)));
	//this->m_inputField.setOutlineRender(true);

	this->m_inputColor = Color(0xffffff, 1.0f);
	this->m_emptyInputColor = Color(0x625565, 1.0f);
	this->m_labelBackgroundColor = Color(0x6b3e75, 1.0f);
	this->m_errorBackgroundColor = Color(0xae2334, 1.0f);
	this->m_feedbackColor = WidgetColor(Color(0x9babb2, 1.0f), Color(0xffffff, 1.0f), Color(0xffffff, 1.0f));

	this->m_label.setColor(this->m_inputColor);
	this->m_input.setColor(this->m_emptyInputColor);
	this->m_errorMessage.setColor(this->m_inputColor);
}

std::wstring Input::getInput()
{
	return this->m_displayedInput;
}

// Returns true whenever some type of input has been saved
bool Input::checkInput(float dt)
{
	this->processInput();

	// Player now wants to type in the field, clear field if needed
	if (m_inputField.checkMouseClick()) {
		this->m_typing = true;

		//Currently we do not have an easy why to clear all characters,
		// So for now it get's cleared everytime it get's pressed on.

		//if (this->m_input.getText() == this->m_label.getText())
		//{
		//  this->m_displayedInput = L"";
		//	this->m_input.setText(L"");
		//}

		this->m_displayedInput = L"";
		this->m_input.setText(L"");
		this->m_input.setColor(this->m_inputColor);
	}

	// Player finished typing, save strings and store them
	if (IO::get()->keyPressed(DirectX::Keyboard::Enter) && this->m_typing) 
	{
		this->m_typing = false;
		if (this->m_displayedInput.empty())
		{
			this->m_input.setColor(this->m_emptyInputColor);
			this->m_input.setText(this->m_label.getText());
		}
		else
		{
			this->m_input.setColor(this->m_inputColor);
		}
		return true;
	}
	return false;
}

// If you want to return and display errors why the input could not be processed this function is needed
// OPS: when a call returns that it succeded this function still needs to be called with render = false!
void Input::setError(std::wstring error, bool render)
{
	this->m_errorMessage.setText(L"Error: " + error);
	this->m_renderError = render;
}
