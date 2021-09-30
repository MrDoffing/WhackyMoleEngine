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

void DropDownSelection::changeBaseColor(UINT32 dropDownHexColor, float dropDownOpacity, UINT32 TextHexColor, float TextOpacity)
{
	//m_selectedDropDownOption.get()->changeBaseColor(dropDownHexColor, dropDownOpacity, TextHexColor, TextOpacity);
	for (unsigned int i = 0; i < m_dropDownOptions.size(); i++)
	{
		//m_dropDownOptions[i].get()->changeBaseColor(dropDownHexColor, dropDownOpacity, TextHexColor, TextOpacity);
	}
	m_text.get()->changeColor(TextHexColor, TextOpacity);
}

void DropDownSelection::changeHoverColor(UINT32 dropDownHexColor, float dropDownOpacity, UINT32 TextHexColor, float TextOpacity)
{
	//m_selectedDropDownOption.get()->changeHoverColor(dropDownHexColor, dropDownOpacity, TextHexColor, TextOpacity);
	for (unsigned int i = 0; i < m_dropDownOptions.size(); i++)
	{
		//m_dropDownOptions[i].get()->changeHoverColor(dropDownHexColor, dropDownOpacity, TextHexColor, TextOpacity);
	}
}

void DropDownSelection::changeClickColor(UINT32 dropDownHexColor, float dropDownOpacity, UINT32 TextHexColor, float TextOpacity)
{
	//m_selectedDropDownOption.get()->changeClickColor(dropDownHexColor, dropDownOpacity, TextHexColor, TextOpacity);
	for (unsigned int i = 0; i < m_dropDownOptions.size(); i++)
	{
		//m_dropDownOptions[i].get()->changeClickColor(dropDownHexColor, dropDownOpacity, TextHexColor, TextOpacity);
	}
}

void DropDownSelection::setSelectedOption(std::wstring text)
{
	m_selectedDropDownOption.get()->ChangeText(text);
}

void DropDownSelection::addDropDownOption(std::wstring text, IDWriteTextFormat* format)
{
	if (m_dropDownOptions.empty())
	{
		m_dropDownOptions.push_back(std::unique_ptr<Button>(new Button(
			D2D1::RectF(
				m_selectedDropDownOption->getPosition().left,
				m_selectedDropDownOption->getPosition().bottom,
				m_selectedDropDownOption->getPosition().right,
				m_selectedDropDownOption->getPosition().bottom + 30.0f),
			format,
			text,
			5.0f)
			)
		);
	}
	else 
	{
		m_dropDownOptions.push_back(std::unique_ptr<Button>(new Button(
			D2D1::RectF(
				m_dropDownOptions.back()->getPosition().left,
				m_dropDownOptions.back()->getPosition().bottom,
				m_dropDownOptions.back()->getPosition().right,
				m_dropDownOptions.back()->getPosition().bottom + 30.0f),
			format,
			text,
			5.0f)
			)
		);
	}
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
