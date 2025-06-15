#include "pch.h"
#include "Checkbox.h"
#include "GamePadHandler.h"

std::unique_ptr<Sound> Checkbox::m_checkedSound;
std::unique_ptr<Sound> Checkbox::m_uncheckedSound;

void Checkbox::createCheckObject()
{
	HRESULT check = Graphics2DFactory::CreatePathGeometry(&m_checkGeometry);
	if (FAILED(check))
	{
		ErrorLogger::logError("(Checkbox::createCheckObject) Failed using the 2Dfactory to create a pathGeometry!\n", check);
	}
	else
	{
		HRESULT check = m_checkGeometry->Open(&m_sink);
		if (FAILED(check))
		{
			ErrorLogger::logError("(Checkbox::createCheckObject) Failed opening the geometry sink!\n", check);
		}
		else
		{
			m_sink->SetFillMode(D2D1_FILL_MODE_WINDING);
			float width = this->m_gridPosition.getAbsolutePosition().m_width;
			float height = this->m_gridPosition.getAbsolutePosition().m_height;

			// Start with the most top right point
			m_sink->BeginFigure(D2D1::Point2F(m_checkBoxPosition.rect.right + (width * 0.45f), m_checkBoxPosition.rect.top + (height * 0.05f)), D2D1_FIGURE_BEGIN_FILLED);

			D2D1_POINT_2F points[] =
			{
				// Add the point furthest to the top
				D2D1::Point2F(m_checkBoxPosition.rect.right + (width * 0.35f), m_checkBoxPosition.rect.top - (height * 0.05f)),

				// Add middle top
				D2D1::Point2F(m_checkBoxPosition.rect.right - (width * 0.7f), m_checkBoxPosition.rect.top + (height * 0.7f)),

				// Add second left top
				D2D1::Point2F(m_checkBoxPosition.rect.left - (width * 0.2f), m_checkBoxPosition.rect.bottom - (height * 0.6f)),

				// Add furthest left
				D2D1::Point2F(m_checkBoxPosition.rect.left - (width * 0.3f), m_checkBoxPosition.rect.bottom - (height * 0.5f)),

				//Add bottom
				D2D1::Point2F(m_checkBoxPosition.rect.right - (width * 0.7f), m_checkBoxPosition.rect.bottom),
			};
			m_sink->AddLines(points, ARRAYSIZE(points));
			m_sink->EndFigure(D2D1_FIGURE_END_CLOSED);



			HRESULT check = m_sink->Close();
			if (FAILED(check))
			{
				ErrorLogger::logError("(Checkbox::createCheckObject) Failed closing the geometry sink!\n", check);
			}
		}
	}
}

Checkbox::Checkbox(GridPosition position, std::shared_ptr<TextFormat> format, std::wstring text, float textDistanceTocheckBox) noexcept
{
	this->m_roundness = 5.0f;
	this->m_gridPosition = position;
	this->m_textDistance = textDistanceTocheckBox;
	this->m_currentTextDistance = textDistanceTocheckBox;

	this->m_checkBoxPosition = D2D1::RoundedRect(this->m_gridPosition.getPosition(), this->m_roundness * this->m_currentScale, this->m_roundness * this->m_currentScale);
	this->m_hitbox = this->m_checkBoxPosition.rect;
	this->createCheckObject();

	if (m_checkedSound.get() == nullptr) {
		m_checkedSound = std::make_unique<Sound>();
		m_checkedSound->setSound("checkbox_check");
		m_checkedSound->setEffects(false);
	}
	if (m_uncheckedSound.get() == nullptr) {
		m_uncheckedSound = std::make_unique<Sound>();
		m_uncheckedSound->setSound("checkbox_uncheck");
		m_uncheckedSound->setEffects(false);
	}

	this->m_text = std::make_unique<Text>(GridPosition(
		m_checkBoxPosition.rect.left - this->m_currentTextDistance,
		m_checkBoxPosition.rect.top,
		m_checkBoxPosition.rect.left - 10.0f,
		m_checkBoxPosition.rect.bottom),
		format,
		text
		);
	this->m_text->setColor(0xffffff, 1.0f);

	this->m_checked = false;
	this->m_hovering = false;
	this->m_checkBoxColor = std::unique_ptr<WidgetColor>(new WidgetColor(Color(0xc7dcd0, 1.0f), Color(0xffffff, 1.0f), Color(0xc7dcd0, 1.0f)));
	this->m_checkColor.m_color = 0xa884f3;
	this->m_checkColor.m_opacity = 1.0f;
}

bool Checkbox::checkMouseHover()
{
	if (!isVisible())
		return false;
	D2D1_RECT_F rect = getLocalRect();
	float2 relativeMP = UIComponent::getRelativeMousePosition();
	return relativeMP.x > rect.left
		&& relativeMP.x < rect.right
		&& relativeMP.y > rect.top
		&& relativeMP.y < rect.bottom
		&& IO::get()->getMouseMode() == DirectX::Mouse::Mode::MODE_ABSOLUTE;
}

// Only knows if the box was clicked, not if it was checked or unchecked
bool Checkbox::checkMouseClick()
{
	return (IO::get()->mousePressed(IO::MouseButton::LEFT) || GP::getInstance()->gamePadPressed(GamePadButton::A)) && checkMouseHover();
}

// Returns true if checkbox was checked
bool Checkbox::checkIfMouseChecked()
{
	m_hovering = checkMouseHover();

	if (checkMouseClick() && !this->m_checked && !this->m_eventHappened)
	{
		this->m_checkedSound->play();
		this->m_checked = true;
		this->m_eventHappened = true;
		return this->m_eventHappened;
	}
	this->m_eventHappened = false;
	return false;
}

// Returns true if checkbox was unchecked
bool Checkbox::checkIfMouseUnchecked()
{
	m_hovering = checkMouseHover();

	if (checkMouseClick() && this->m_checked && !this->m_eventHappened)
	{
		this->m_uncheckedSound->play();
		this->m_checked = false;
		this->m_eventHappened = true;
		return this->m_eventHappened;
	}
	this->m_eventHappened = false;
	return false;
}

void Checkbox::setText(std::wstring text)
{
	this->m_text->setText(text);
}

void Checkbox::setText(std::string text)
{
	std::wstring wText = std::wstring(text.begin(), text.end());
	setText(wText);
}

void Checkbox::setCheckBoxColor(Color baseColor, Color hoverColor, Color clickColor)
{
	this->m_checkBoxColor->setBaseColor(baseColor);
	this->m_checkBoxColor->setHoverColor(hoverColor);
	this->m_checkBoxColor->setClickColor(clickColor);
}

void Checkbox::setTextColor(Color baseColor)
{
	this->m_text->setColor(baseColor.m_color, baseColor.m_opacity);
}

void Checkbox::setCheckedStatus(bool status)
{
	this->m_checked = status;
}

D2D1_RECT_F Checkbox::getPosition() const
{
	return m_checkBoxPosition.rect;
}

void Checkbox::scale()
{
	this->m_gridPosition.scaleWidget(this->m_currentScale);
	this->m_currentTextDistance = this->m_textDistance * this->m_currentScale;
	this->update();
}

// Updates the checkbox based on the provided grid information
void Checkbox::update()
{
	// Create and calculate the checkbox
	this->m_checkBoxPosition = D2D1::RoundedRect(this->m_gridPosition.getPosition(), this->m_roundness * this->m_currentScale, this->m_roundness * this->m_currentScale);

	// Update the text
	this->m_text->setAbsolutePosition(
		m_checkBoxPosition.rect.left - this->m_currentTextDistance,
		m_checkBoxPosition.rect.left - (10.0f * this->m_currentScale),
		m_checkBoxPosition.rect.top,
		m_checkBoxPosition.rect.bottom
	);

	// Recreate the new check object as they are both position based
	this->createCheckObject();
}

void Checkbox::draw(const D2D1::Matrix3x2F& transform)
{
	checkMouseClick();

	//If it has been clicked on
	if (m_hovering)
	{
		this->setBrush(m_checkBoxColor->getHoverColor().m_color, m_checkBoxColor->getHoverColor().m_opacity);
	}
	// If player is hovering
	else if (m_checked)
	{
		this->setBrush(m_checkBoxColor->getClickColor().m_color, m_checkBoxColor->getClickColor().m_opacity);
	}
	// Otherwise base color
	else
	{
		this->setBrush(m_checkBoxColor->getBaseColor().m_color, m_checkBoxColor->getBaseColor().m_opacity);
	}
	// Draw base rectangle
	Graphics2D::DrawRoundedRectangle(m_checkBoxPosition, m_brush.Get(), 2.0f);

	// Draw checkmark
	if (m_checked)
	{
		this->setBrush(m_checkColor.m_color, m_checkColor.m_opacity);
		Graphics2D::FillGeometry(m_checkGeometry.Get(), m_brush.Get());
	}
	this->m_text->render(transform);
}
