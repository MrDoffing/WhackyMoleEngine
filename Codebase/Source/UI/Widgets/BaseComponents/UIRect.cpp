#include "pch.h"
#include "UIRect.h"

UIRect UIRect::move(float x, float y) const
{
	return UIRect(left + x, top + y, right + x, bottom + y);
}

UIRect UIRect::move(float2 movement) const
{
	return UIRect(left + movement.x, top + movement.y, right + movement.x, bottom + movement.y);
}

UIRect UIRect::inset(float leftEdge, float topEdge, float rightEdge, float bottomEdge) const
{
	return UIRect(left + leftEdge, top + topEdge, right - rightEdge, bottom - bottomEdge);
}

UIRect UIRect::inset(float horEdge, float verEdge) const
{
	return inset(horEdge, verEdge, horEdge, verEdge);
}

UIRect UIRect::inset(float padding) const
{
	return inset(padding, padding, padding, padding);
}

float2 UIRect::edge(HorAlign horAlign, VerAlign verAlign) const
{
	float horFactor = (horAlign == HorAlign::Left ? 0.f : (horAlign == HorAlign::Center ? 0.5f : 1.f));
	float verFactor = (verAlign == VerAlign::Top ? 0.f : (verAlign == VerAlign::Center ? 0.5f : 1.f));
	float2 s = this->size();
	return float2(left + s.x * horFactor, top + s.y * verFactor);
}

float2 UIRect::center() const
{
	return float2((left + right) / 2, (top + bottom) / 2);
}

float2 UIRect::size() const
{
	return float2(width(), height());
}

float UIRect::width() const
{
	return right - left;
}

float UIRect::height() const
{
	return bottom - top;
}

void UIRect::operator=(const D2D1_RECT_F& rect)
{
	this->left = rect.left;
	this->top = rect.top;
	this->right = rect.right;
	this->bottom = rect.bottom;
}

UIRect::UIRect(float left, float top, float right, float bottom)
{
	this->left = left;
	this->top = top;
	this->right = right;
	this->bottom = bottom;
}

UIRect::UIRect(float2 position, float2 size, HorAlign horAlign, VerAlign verAlign)
{
	float horFactor = (horAlign == HorAlign::Left ? 0.f : (horAlign == HorAlign::Center ? 0.5f : 1.f));
	float verFactor = (verAlign == VerAlign::Top ? 0.f : (verAlign == VerAlign::Center ? 0.5f : 1.f));
	this->left = position.x - size.x * horFactor;
	this->top = position.y - size.y * verFactor;
	this->right = this->left + size.x;
	this->bottom = this->top + size.y;
}

UIRect::UIRect(const D2D1_RECT_F& rect)
{
	this->left = rect.left;
	this->top = rect.top;
	this->right = rect.right;
	this->bottom = rect.bottom;
}
