#include "pch.h"
#include "DropDownSelection.h"
#include "GamePadHandler.h"

DropDownSelection::DropDownSelection(GridPosition position, std::shared_ptr<TextFormat> descriptiveFormat, std::shared_ptr<TextFormat> dropDownFormat, std::wstring description, std::wstring SelectedDropDown, float textDistanceToDropDown) noexcept
{
	this->m_gridPosition = position;
	this->m_selectedDropDownOption = std::unique_ptr<Button>(new Button(this->m_gridPosition, dropDownFormat, SelectedDropDown, 5.0f * this->m_currentScale));
	this->m_selectedDropDownOption->setTextColor(Color(0xffffff, 1.0f), Color(0xffffff, 1.0f), Color(0xffffff, 1.0f));
	this->m_selectedDropDownOption->setButtonColor(Color(0x6b3e75, 1.0f), Color(0x905ea9, 1.0f), Color(0x45293f, 1.0f));
	this->m_selectedDropDownOption->displayTextDropShadow(false);
	this->m_optionWidth = this->m_selectedDropDownOption->getPosition().m_bottom - this->m_selectedDropDownOption->getPosition().m_top;

	float m_textPadding = 5.0f;
	this->m_adjustment = 5.0f;

	//Create option object
	m_dropDownOptions.push_back(std::make_unique<Button>(GridPosition(
		m_selectedDropDownOption->getPosition().m_left,
		m_selectedDropDownOption->getPosition().m_right,
		m_selectedDropDownOption->getPosition().m_bottom,
		m_selectedDropDownOption->getPosition().m_bottom + this->m_optionWidth),
		dropDownFormat,
		SelectedDropDown,
		m_textPadding,
		0.0f)
	);

	this->m_dropDownOptions.back()->setScalable(false);

	// Change text color for the recently added button/option.
	this->m_dropDownOptions.back()->setTextColor(Color(0xffffff, 1.0f), Color(0xffffff, 1.0f), Color(0xffffff, 1.0f));
	this->m_dropDownOptions.back()->setButtonColor(Color(0x6b3e75, 1.0f), Color(0x905ea9, 1.0f), Color(0x45293f, 1.0f));
	this->m_dropDownOptions.back()->displayTextDropShadow(false);
	this->m_dropDownOptions.back()->displayRoundedButtonCorners(false);

	// Create text object
	this->m_textDistance = textDistanceToDropDown;
	this->m_currentTextDistance = textDistanceToDropDown;
	this->m_text = std::make_unique<Text>(GridPosition(
		this->m_selectedDropDownOption.get()->getPosition().m_left - this->m_currentTextDistance,
		this->m_selectedDropDownOption.get()->getPosition().m_left - 10.0f,
		this->m_selectedDropDownOption.get()->getPosition().m_top,
		this->m_selectedDropDownOption.get()->getPosition().m_bottom),
		descriptiveFormat,
		description
		);
	this->m_renderDropDown = false;

	this->m_separatorColor.m_color = 0xfbb954;
	this->m_separatorColor.m_opacity = 1.0;
}

bool DropDownSelection::checkMouseHover()
{
	if (!isVisible())
		return false;
	if (m_renderDropDown)
	{
		for (unsigned int i = 0; i < m_dropDownOptions.size(); i++)
		{
			m_dropDownOptions[i].get()->checkMouseHover();
		}
	}
	return false;
}

bool DropDownSelection::checkMouseClick()
{
	if (m_selectedDropDownOption.get()->checkMouseClick())
	{
		m_renderDropDown = !m_renderDropDown;
	}
	else if (m_renderDropDown)
	{
		// if player clicked and it was none of the options (the all returned false)
		bool clickedAny = false;
		for (unsigned int i = 0; i < m_dropDownOptions.size(); i++)
		{
			if (m_dropDownOptions[i].get()->checkMouseClick())
			{
				setSelectedOption(m_dropDownOptions[i].get()->getText());
				m_selectedTextOption = m_dropDownOptions[i].get()->getText();
				m_renderDropDown = false;
				clickedAny = true;
				return true;
			}
		}
		if ((!clickedAny && IO::get()->mouseReleased(IO::MouseButton::LEFT) || GP::getInstance()->gamePadReleased(GamePadButton::A)))
		{
			m_renderDropDown = false;
		}
	}

	return false;
}

void DropDownSelection::changeSelectedColor(Color baseColor, Color hoverColor, Color clickColor)
{
	m_selectedDropDownOption->setButtonColor(baseColor, hoverColor, clickColor);
}

void DropDownSelection::changeOptionColor(Color baseColor, Color hoverColor, Color clickColor)
{
	for (unsigned int i = 0; i < this->m_dropDownOptions.size(); i++)
	{
		m_dropDownOptions[i].get()->setButtonColor(baseColor, hoverColor, clickColor);
	}
}

void DropDownSelection::setSelectedOption(std::wstring text)
{
	m_selectedDropDownOption.get()->setText(text);
}

void DropDownSelection::addDropDownOption(std::wstring text, std::shared_ptr<TextFormat> format)
{
	float m_textPadding = 5.0f;

	//Create option object
	m_dropDownOptions.push_back(std::make_unique<Button>(
		GridPosition(
			m_dropDownOptions.back()->getPosition().m_left,
			m_dropDownOptions.back()->getPosition().m_right,
			m_dropDownOptions.back()->getPosition().m_bottom,
			m_dropDownOptions.back()->getPosition().m_bottom + this->m_optionWidth),
		format,
		text,
		m_textPadding,
		0.0f)
	);

	// Change text color for the recently added button/option.
	this->m_dropDownOptions.back()->setTextColor(Color(0xffffff, 1.0f), Color(0xffffff, 1.0f), Color(0xffffff, 1.0f));
	this->m_dropDownOptions.back()->setButtonColor(Color(0x6b3e75, 1.0f), Color(0x905ea9, 1.0f), Color(0x45293f, 1.0f));
	this->m_dropDownOptions.back()->displayTextDropShadow(false);
	this->m_dropDownOptions.back()->displayRoundedButtonCorners(false);
	this->m_dropDownOptions.back()->setScalable(false);
}

std::wstring DropDownSelection::getSelectedTextOption()
{
	return m_selectedTextOption;
}

bool DropDownSelection::renderingDropdown()
{
	return m_renderDropDown;
}

void DropDownSelection::scale()
{
	this->m_gridPosition.scaleWidget(this->m_currentScale);
	this->m_adjustment = 5.0f * this->m_currentScale;
	this->m_currentTextDistance = this->m_textDistance * this->m_currentScale;
	this->update();
}

void DropDownSelection::update()
{
	this->m_gridPosition.getPosition();
	this->m_selectedDropDownOption->setAbsolutePosition(
		this->m_gridPosition.getAbsolutePosition().m_left,
		this->m_gridPosition.getAbsolutePosition().m_right,
		this->m_gridPosition.getAbsolutePosition().m_top,
		this->m_gridPosition.getAbsolutePosition().m_bottom);

	this->m_optionWidth = this->m_selectedDropDownOption->getPosition().m_bottom - this->m_selectedDropDownOption->getPosition().m_top;

	m_dropDownOptions[0]->setAbsolutePosition(
		this->m_gridPosition.getAbsolutePosition().m_left,
		this->m_gridPosition.getAbsolutePosition().m_right,
		this->m_gridPosition.getAbsolutePosition().m_bottom,
		this->m_gridPosition.getAbsolutePosition().m_bottom + this->m_optionWidth);

	for (unsigned int i = 1; i < m_dropDownOptions.size(); i++)
	{
		m_dropDownOptions[i]->setAbsolutePosition(
			m_dropDownOptions[i - 1]->getPosition().m_left,
			m_dropDownOptions[i - 1]->getPosition().m_right,
			m_dropDownOptions[i - 1]->getPosition().m_bottom,
			m_dropDownOptions[i - 1]->getPosition().m_bottom + this->m_optionWidth);
	}

	this->m_text->setAbsolutePosition(
		this->m_gridPosition.getAbsolutePosition().m_left - this->m_currentTextDistance,
		this->m_gridPosition.getAbsolutePosition().m_left - (10.0f * this->m_currentScale),
		this->m_gridPosition.getAbsolutePosition().m_top,
		this->m_gridPosition.getAbsolutePosition().m_bottom);
}

void DropDownSelection::draw(const D2D1::Matrix3x2F& transform)
{
	this->checkMouseHover();
	this->m_text->render(transform);
	this->m_selectedDropDownOption->render(transform);
	if (m_renderDropDown)
	{
		this->setBrush(m_separatorColor.m_color, m_separatorColor.m_opacity);
		Graphics2D::DrawLine(
			D2D1::Point2F(m_selectedDropDownOption->getPosition().m_left, m_selectedDropDownOption->getPosition().m_bottom),
			D2D1::Point2F(m_selectedDropDownOption->getPosition().m_right, m_selectedDropDownOption->getPosition().m_bottom),
			m_brush.Get(),
			5.0f * this->m_currentScale
		);
		for (unsigned int i = 0; i < m_dropDownOptions.size(); i++)
		{
			m_dropDownOptions[i]->render(transform);
			Graphics2D::DrawLine(
				D2D1::Point2F(m_dropDownOptions[i]->getPosition().m_left, m_dropDownOptions[i]->getPosition().m_bottom),
				D2D1::Point2F(m_dropDownOptions[i]->getPosition().m_right, m_dropDownOptions[i]->getPosition().m_bottom),
				m_brush.Get(),
				2.5f * this->m_currentScale
			);
		}
	}
}
