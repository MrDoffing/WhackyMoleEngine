#pragma once

enum class HorAlign {
	Left, Center, Right
};
enum class VerAlign {
	Top, Center, Bottom
};

class UIRect : public D2D1_RECT_F
{
public:

	UIRect move(float x, float y) const;
	UIRect move(float2 movement) const;
	UIRect inset(float leftEdge, float topEdge, float rightEdge, float bottomEdge) const;
	UIRect inset(float horEdge, float verEdge) const;
	UIRect inset(float padding) const;

	float2 edge(HorAlign horAlign = HorAlign::Left, VerAlign verAlign = VerAlign::Top) const;
	float2 center() const;
	float2 size() const;
	float width() const;
	float height() const;

	void operator=(const D2D1_RECT_F& rect);
	UIRect(float left = 0.f, float top = 0.f, float right = 0.f, float bottom = 0.f);
	UIRect(float2 position, float2 size, HorAlign horAlign = HorAlign::Center, VerAlign verAlign = VerAlign::Center);
	UIRect(const D2D1_RECT_F& rect);
};