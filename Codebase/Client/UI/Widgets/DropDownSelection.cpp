#include "pch.h"
#include "DropDownSelection.h"

DropDownSelection::DropDownSelection(D2D1_RECT_F DropDownPosition, IDWriteTextFormat* descriptiveFormat, IDWriteTextFormat* dropDownFormat, std::wstring description, std::wstring SelectedDropDown) noexcept
{
	this->m_selectedDropDownOption = std::unique_ptr<Button>(new Button(DropDownPosition, dropDownFormat, SelectedDropDown, 5.0f));
	addDropDownOption(SelectedDropDown, dropDownFormat);

	this->m_textDistanceToDropDown = 200.0f;
	this->m_text = std::unique_ptr<Text>(new Text(D2D1::RectF(
		this->m_selectedDropDownOption.get()->getPosition().left - this->m_textDistanceToDropDown,
		this->m_selectedDropDownOption.get()->getPosition().top,
		this->m_selectedDropDownOption.get()->getPosition().left - 10.0f,
		this->m_selectedDropDownOption.get()->getPosition().bottom),
		descriptiveFormat,
		description)
		);
	this->m_renderDropDown = false;
}

bool DropDownSelection::checkMouseHover()
{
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
		m_renderDropDown = true;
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
				m_renderDropDown = false;
				clickedAny = true;
				return true;
			}
		}
		if (!clickedAny && IO::get()->mouseReleased(IO::MouseButton::LEFT)) 
		{
			m_renderDropDown = false;
		}
	}
	return false;
}

void DropDownSelection::changeSelectedColor(Color baseColor, Color hoverColor, Color clickColor)
{
	m_selectedDropDownOption->changeButtonColor(baseColor, hoverColor, clickColor);

}

void DropDownSelection::changeOptionColor(Color baseColor, Color hoverColor, Color clickColor)
{
	for (unsigned int i = 0; i < this->m_dropDownOptions.size(); i++)
	{
		m_dropDownOptions[i].get()->changeButtonColor(baseColor, hoverColor, clickColor);
	}
}

void DropDownSelection::setSelectedOption(std::wstring text)
{
	m_selectedDropDownOption.get()->ChangeText(text);
}

void DropDownSelection::addDropDownOption(std::wstring text, IDWriteTextFormat* format)
{
	D2D1_RECT_F nearestOption;
	if (m_dropDownOptions.empty())
	{
		nearestOption = m_selectedDropDownOption->getPosition();
	}
	else 
	{
		nearestOption = m_dropDownOptions.back()->getPosition();
	}
	m_dropDownOptions.push_back(std::unique_ptr<Button>(new Button(
		D2D1::RectF(
			nearestOption.left,
			nearestOption.bottom,
			nearestOption.right,
			nearestOption.bottom + 30.0f),
		format,
		text,
		5.0f,
		0.0f))
	);
}

void DropDownSelection::update()
{

}

void DropDownSelection::render()
{
	this->checkMouseHover();
	this->m_selectedDropDownOption.get()->render();
	this->m_text.get()->render();
	if (m_renderDropDown)
	{
		for (unsigned int i = 0; i < m_dropDownOptions.size(); i++)
		{
			m_dropDownOptions[i].get()->render();
		}
	}
}
