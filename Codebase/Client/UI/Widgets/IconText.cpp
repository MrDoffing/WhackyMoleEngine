#include "pch.h"
#include "IconText.h"

void IconText::scale()
{
}

void IconText::update()
{
}

IconText::IconText(GridPosition position, std::shared_ptr<TextFormat> format) noexcept
{
	this->m_distance = 10.0f;
}

void IconText::flipIconAndTextPosition()
{
}

void IconText::setDistanceBetweenIconText(float distance)
{
	this->m_distance = distance;
}

void IconText::render()
{
}
