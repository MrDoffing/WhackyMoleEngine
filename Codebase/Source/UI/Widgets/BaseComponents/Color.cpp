#include "pch.h"
#include "Color.h"


WidgetColor::WidgetColor(Color baseColor, Color hoverColor, Color clickColor) noexcept
{
	this->m_base = baseColor;
	this->m_hover = hoverColor;
	this->m_click = clickColor;
}

void WidgetColor::setBaseColor(Color baseColor)
{
	this->m_base = baseColor;
}

void WidgetColor::setHoverColor(Color hoverColor)
{
	this->m_hover = hoverColor;
}

void WidgetColor::setClickColor(Color clickColor)
{
	this->m_click = clickColor;
}

Color WidgetColor::getBaseColor()
{
	return this->m_base;
}

Color WidgetColor::getHoverColor()
{
	return this->m_hover;
}

Color WidgetColor::getClickColor()
{
	return this->m_click;
}
