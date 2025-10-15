#include "pch.h"
#include "Input.h"

void Input::resetCadetTimer()
{
	this->m_cadetTimer = 1.0f;
	this->m_renderCadet = true;
}

void Input::turnOffMessageRender()
{
	this->m_renderError = false;
	this->m_renderWarning = false;
}

void Input::drawCaret()
{
	this->updateCaretPosition();

	// Respect user settings.
	DWORD caretWidth = 1;
	SystemParametersInfo(SPI_GETCARETWIDTH, 0, OUT & caretWidth, 0);
	DWORD halfCaretWidth = caretWidth / 2u;

	float layoutOriginX = this->m_input.getUIPosition().getLeftEdge();
	float layoutOriginY = this->m_input.getUIPosition().getTopEdge();

	// Draw a thin rectangle.
	D2D1_RECT_F caretRect = D2D1::RectF(
		layoutOriginX + this->m_caretX - halfCaretWidth,
		layoutOriginY + this->m_caretPositionMetrics.top,
		layoutOriginX + this->m_caretX + (caretWidth - halfCaretWidth),
		layoutOriginY + this->m_caretPositionMetrics.top + this->m_caretPositionMetrics.height
	);

	if (this->m_renderCadet)
	{
		if (this->m_renderError)
		{
			this->setBrush(this->m_errorBackgroundColor.m_color, this->m_errorBackgroundColor.m_opacity);
		}
		else if (this->m_renderWarning)
		{
			this->setBrush(this->m_warningBackgroundColor.m_color, this->m_warningBackgroundColor.m_opacity);
		}
		else if (this->m_typing)
		{
			this->setBrush(this->m_typingColor.m_color, this->m_typingColor.m_opacity);
		}
		else
		{
			this->setBrush(this->m_feedbackColor.getBaseColor().m_color, this->m_feedbackColor.getBaseColor().m_opacity);
		}
		Graphics2D::FillRectangle(&caretRect, this->m_brush.Get());
	}
}

void Input::draw(const D2D1::Matrix3x2F& transform)
{
	// Render input
	this->m_input.render(transform);


	if (this->m_typing)
	{
		Graphics2D::SetTransform(transform);
		this->drawCaret();
	}

	// Render label
	if (this->m_renderError)
	{
		this->m_label.setColor(this->m_errorBackgroundColor);
	}
	else if (this->m_renderWarning)
	{
		this->m_label.setColor(this->m_warningBackgroundColor);
	}
	else
	{
		if (this->m_typing)
		{
			this->m_label.setColor(this->m_typingColor);
		}
		else if (this->m_inputField->checkMouseHover())
		{
			this->m_label.setColor(this->m_feedbackColor.getHoverColor());
		}
		else if (this->m_inputField->checkMouseClick())
		{
			this->m_label.setColor(this->m_feedbackColor.getClickColor());
		}
		else
		{
			this->m_label.setColor(this->m_feedbackColor.getBaseColor());
		}
	}

	if ((this->m_typing || !this->m_empty) && this->m_renderLabel)
	{
		this->m_label.render(transform);
	}

	// Render error message if there is one
	if (this->m_renderError)
	{
		this->setBrush(this->m_errorBackgroundColor.m_color, this->m_errorBackgroundColor.m_opacity);
		Graphics2D::SetTransform(transform);
		Graphics2D::FillRectangle(this->m_bottomBackground, this->m_brush.Get());

		this->m_message.render(transform);
	}
	// Otherwise render warning if there is one
	else if (this->m_renderWarning)
	{
		this->setBrush(this->m_warningBackgroundColor.m_color, this->m_warningBackgroundColor.m_opacity);
		Graphics2D::SetTransform(transform);
		Graphics2D::FillRectangle(this->m_bottomBackground, this->m_brush.Get());
		this->m_message.render(transform);
	}
	// If there is neither, render feedback based on mouse and input
	else
	{
		if (this->m_typing)
		{
			this->setBrush(this->m_typingColor.m_color, this->m_typingColor.m_opacity);
		}
		else if (this->m_inputField->checkMouseHover())
		{
			this->setBrush(this->m_feedbackColor.getHoverColor().m_color, this->m_feedbackColor.getHoverColor().m_opacity);
		}
		else if (this->m_inputField->checkMouseClick())
		{
			this->setBrush(this->m_feedbackColor.getClickColor().m_color, this->m_feedbackColor.getClickColor().m_opacity);
		}
		else
		{
			this->setBrush(this->m_feedbackColor.getBaseColor().m_color, this->m_feedbackColor.getBaseColor().m_opacity);
		}
		Graphics2D::SetTransform(transform);
		Graphics2D::FillRectangle(this->m_bottomBackground, this->m_brush.Get());
	}
}

void Input::refreshUI()
{
	this->m_inputField->setUIPosition(this->m_UIPosition);

	this->m_input.setUIPosition(UIPosition(
		this->m_inputField->getUIPosition().getLeftEdge() + this->m_textPadding,
		this->m_inputField->getUIPosition().getRightEdge() - this->m_textPadding,
		this->m_inputField->getUIPosition().getBottomEdge() - this->m_textPadding - this->m_textInputHeight,
		this->m_inputField->getUIPosition().getBottomEdge() + this->m_textPadding
	));

	/*
	this->m_input.setUIPosition(UIPosition(
		this->m_inputField->getUIPosition().getLeftEdge() + this->m_textPadding,
		this->m_inputField->getUIPosition().getRightEdge() - this->m_textPadding,
		this->m_inputField->getUIPosition().getBottomEdge() - this->m_textPadding - this->m_textInputHeight,
		this->m_inputField->getUIPosition().getBottomEdge() + this->m_textPadding
	));
	*/

	m_input.setUIPosition(UIPosition(m_inputField->getUIPosition()));

	this->m_labelBackground = D2D1::RectF(
		this->m_inputField->getUIPosition().getLeftEdge(),
		this->m_inputField->getUIPosition().getTopEdge(),
		this->m_inputField->getUIPosition().getRightEdge(),
		this->m_inputField->getUIPosition().getTopEdge() + this->m_labelBarHeight);

	/*
	this->m_label.setUIPosition(UIPosition(
		this->m_labelBackground.left + this->m_textPadding,
		this->m_labelBackground.right,
		this->m_labelBackground.top + this->m_textPadding,
		this->m_labelBackground.bottom
	));*/

	m_label.setUIPosition(UIPosition(m_labelBackground));

	this->m_bottomBackground = D2D1::RectF(
		this->m_inputField->getUIPosition().getLeftEdge(),
		this->m_inputField->getUIPosition().getBottomEdge(),
		this->m_inputField->getUIPosition().getRightEdge(),
		this->m_inputField->getUIPosition().getBottomEdge() + this->m_labelBarHeight);

	/*
	this->m_message.setUIPosition(UIPosition(
		this->m_inputField->getUIPosition().getLeftEdge() + this->m_textPadding,
		this->m_inputField->getUIPosition().getRightEdge(),
		this->m_inputField->getUIPosition().getBottomEdge() + this->m_bottomBarHeight,
		this->m_inputField->getUIPosition().getBottomEdge() + this->m_bottomBarHeight + this->m_labelBarHeight
	));*/

	m_message.setUIPosition(UIPosition(m_bottomBackground));
}

void Input::updateInputFeedback(bool remove)
{
	this->turnOffMessageRender();
	this->resetCadetTimer();
	if (this->m_textPositon != UINT32_MAX)
	{
		if (remove)
		{
			this->m_textPositon--;
		}
		else {
			this->m_textPositon++;
		}
	}
}

void Input::updateCaretPosition()
{
	BOOL isTrailingHit = false;
	// Map text position index to caret coordinate and hit-test rectangle.
	this->m_input.getTextLayout()->HitTestTextPosition(
		this->m_textPositon,
		isTrailingHit,
		OUT & this->m_caretX,
		OUT & this->m_caretY,
		OUT & this->m_caretPositionMetrics
	);

	this->m_caretPositon = this->m_caretPositionMetrics.textPosition;
}

// Function used for the blinking effect of the cadet
void Input::updateCaretBlink(float dt)
{
	this->m_cadetTimer -= dt;
	if (this->m_cadetTimer < 0.5f && this->m_cadetTimer > 0.0f) {
		this->m_renderCadet = false;
	}
	else if (this->m_cadetTimer < 0.0f)
	{
		this->resetCadetTimer();
	}
}

void Input::processMouseInput()
{
	if (this->m_typing)
	{
		// player is already allowed to type and they clicked somewhere, process the new cadet position
		float2 relativeMousePos = UIComponent::getRelativeMousePosition();
		float pointX = relativeMousePos.x - this->m_input.getUIPosition().getLeftEdge();
		float pointY = relativeMousePos.y - this->m_input.getUIPosition().getTopEdge();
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

		if (isInside)
		{
			this->m_textPositon = hitTestMetrics.textPosition;
		}
		else
		{
			this->m_textPositon = UINT32_MAX;
		}
		this->resetCadetTimer();
		this->updateCaretPosition();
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

	if (IO::get()->keyPressed(DirectX::Keyboard::Back) && this->m_displayedInput.size() > 0 && this->m_caretPositon > 0)
	{
		this->m_displayedInput.erase(this->m_caretPositon - 1, 1);
		updateInputFeedback(true);
	}
	else if (this->m_displayedInput.length() > this->m_inputLimit)
	{
		this->setWarning(L"max characters reached");
	}
	else if (in >= 48 && in <= 90)
	{
		this->m_displayedInput.insert(this->m_caretPositon, 1, char(in));
		updateInputFeedback(false);
	}
	else if (in >= 187 && in <= 190)
	{
		this->m_displayedInput.insert(this->m_caretPositon, 1, char(in - 144));
		updateInputFeedback(false);
	}
	else if (in == 32)
	{
		this->m_displayedInput.insert(this->m_caretPositon, L" ");
		updateInputFeedback(false);
	}

	//TODO: add so you can move the cadet with the arrow keys
	//TODO: add logic here to make sure input does not overflow over the UI
	//TODO: add logic here to make sure you can hold down the backspace to delete multiple characters (with some timer)
	//TODO: add logic to make sure you can hold down any key to add multiple of it (with some timer)
	//TODO: make so it can handle small characters as well
	//TODO: add so it can handle special characters that requries two keys to be held down

	this->m_input.setText(this->m_displayedInput);
}

Input::Input(UIPosition position, std::wstring label, float textScale) noexcept
{
	// Set position of the objects
	this->m_UIPosition = position;
	this->m_inputField = std::make_shared<PlainSquare>(this->m_UIPosition);
	UINode::addChild(m_inputField);

	/*
	this->m_input.setUIPosition(UIPosition(
		this->m_inputField->getUIPosition().getLeftEdge() + this->m_textPadding,
		this->m_inputField->getUIPosition().getRightEdge() - this->m_textPadding,
		this->m_inputField->getUIPosition().getBottomEdge() - this->m_textPadding - this->m_textInputHeight,
		this->m_inputField->getUIPosition().getBottomEdge() + this->m_textPadding
	));*/

	m_input.setUIPosition(UIPosition(m_inputField->getUIPosition()));

	this->m_labelBackground = D2D1::RectF(
		this->m_inputField->getUIPosition().getLeftEdge(),
		this->m_inputField->getUIPosition().getTopEdge(),
		this->m_inputField->getUIPosition().getRightEdge(),
		this->m_inputField->getUIPosition().getTopEdge() + this->m_labelBarHeight);

	this->m_label.setUIPosition(UIPosition(
		this->m_labelBackground.left + this->m_textPadding,
		this->m_labelBackground.right,
		this->m_labelBackground.top + this->m_textPadding,
		this->m_labelBackground.bottom
	));

	this->m_bottomBackground = D2D1::RectF(
		this->m_inputField->getUIPosition().getLeftEdge(),
		this->m_inputField->getUIPosition().getBottomEdge(),
		this->m_inputField->getUIPosition().getRightEdge(),
		this->m_inputField->getUIPosition().getBottomEdge() + this->m_labelBarHeight);

	this->m_message.setUIPosition(UIPosition(
		this->m_inputField->getUIPosition().getLeftEdge() + this->m_textPadding,
		this->m_inputField->getUIPosition().getRightEdge(),
		this->m_inputField->getUIPosition().getBottomEdge() + this->m_bottomBarHeight,
		this->m_inputField->getUIPosition().getBottomEdge() + this->m_bottomBarHeight + this->m_labelBarHeight
	));

	// Create and set formats
	std::shared_ptr<TextFormat> labelFormat = std::make_shared<TextFormat>(L"Blogger Sans", 15.0f * textScale);
	std::shared_ptr<TextFormat> inputFormat = std::make_shared<TextFormat>(L"Blogger Sans", 25.0f * textScale);
	std::shared_ptr<TextFormat> errorFormat = std::make_shared<TextFormat>(L"Blogger Sans", 10.0f);
	labelFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	inputFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	errorFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	inputFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

	this->m_label.setFormat(labelFormat);
	this->m_input.setFormat(inputFormat);
	this->m_message.setFormat(errorFormat);

	this->m_label.setText(label);
	this->m_input.setText(label);
	this->m_message.setText(L"Error: ");

	// Set color
	this->m_inputField->setColor(WidgetColor(Color(0x2e222f, 0.8f), Color(0x2e222f, 0.8f), Color(0x2e222f, 0.8f)));

	this->m_inputColor = Color(0xffffff, 1.0f);
	this->m_emptyInputColor = Color(0x625565, 1.0f);
	this->m_errorBackgroundColor = Color(0xae2334, 1.0f);
	this->m_warningBackgroundColor = Color(0xf79617, 1.0f);
	this->m_typingColor = Color(0x905ea9, 1.0f);
	this->m_feedbackColor = WidgetColor(Color(0x625565, 1.0f), Color(0x7f708a, 1.0f), Color(0xffffff, 1.0f));
	this->m_input.setColor(this->m_emptyInputColor);

	refreshUI();
}

std::wstring Input::getInput()
{
	return this->m_displayedInput;
}

// Returns true whenever some type of input has been saved
bool Input::checkInput(float dt)
{
	bool finishTyping = false;

	// Player wants to interact with the field, process their mouse input
	if (m_inputField->checkMouseClick())
	{
		this->processMouseInput();
	}
	else
	{
		if (this->m_typing && !m_inputField->checkMouseHover() && IO::get()->mousePressed(IO::MouseButton::LEFT))
		{
			this->m_typing = false;

			if (this->m_displayedInput.empty())
			{
				this->m_empty = true;
				this->m_input.setColor(this->m_emptyInputColor);
				this->m_input.setText(this->m_label.getText());
			}
			else
			{
				finishTyping = true;
				this->m_empty = false;
			}
		}
	}

	// If player is already allowed to type, process their input
	if (this->m_typing)
	{
		// Player finished typing by pressing enter, save and return their input
		if (IO::get()->keyPressed(DirectX::Keyboard::Enter))
		{
			this->turnOffMessageRender();
			this->m_typing = false;

			// If player left the string empty, set it to the label text as place holder
			if (this->m_displayedInput.empty())
			{
				this->m_empty = true;
				this->m_input.setColor(this->m_emptyInputColor);
				this->m_input.setText(this->m_label.getText());
			}
			else
			{
				this->m_empty = false;
				this->m_input.setColor(this->m_inputColor);
			}
			finishTyping = true;
		}
		// Player was not done with their input, process it 
		else
		{
			this->processInput();
			this->updateCaretBlink(dt);
		}
	}
	return finishTyping;
}

void Input::setRenderLabel(bool state)
{
	m_renderLabel = state;
}

void Input::setInputLimit(int limit)
{
	m_inputLimit = limit;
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

void Input::setInput(std::wstring text)
{
	if (text.length() > this->m_inputLimit) {
		m_displayedInput = std::wstring(text.begin(), text.begin() + this->m_inputLimit);
		this->setWarning(L"max characters reached");
	}
	else
		m_displayedInput = text;
	m_input.setText(m_displayedInput);
	this->m_empty = (m_displayedInput.length() > 0);
}
