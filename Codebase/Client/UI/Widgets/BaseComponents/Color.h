#pragma once
// In majority of the objects there will exist a base color, hover color and click color. 
// To make widgets less cluttered these classes and structs will manage all of the color storage.
struct Color
{
	UINT32 m_color;
	float m_opacity;
	Color(UINT32 color = 0xffffff, float opacity = 1.0f)
	{
		m_color = color;
		m_opacity = opacity;
	}
	Color(D2D1_COLOR_F color) {
		m_color = (int(color.r * 255) << 0) + (int(color.g * 255) << 8) + (int(color.b * 255) << 16);
		m_opacity = color.a;
	}
	Color(float3 color, float opacity) {
		m_color = (int(color.x * 255) << 0) + (int(color.y * 255) << 8) + (int(color.z * 255) << 16);
		m_opacity = opacity;
	}
	Color(float4 color) {
		m_color = (int(color.x * 255) << 0) + (int(color.y * 255) << 8) + (int(color.z * 255) << 16);
		m_opacity = color.w;
	}
};

class WidgetColor
{
private:
	Color m_base;
	Color m_hover;
	Color m_click;
public:
	WidgetColor(Color baseColor = Color(), Color hoverColor = Color(), Color clickColor = Color()) noexcept;
	virtual ~WidgetColor() = default;

	void setBaseColor(Color baseColor);
	void setHoverColor(Color hoverColor);
	void setClickColor(Color clickColor);

	Color getBaseColor();
	Color getHoverColor();
	Color getClickColor();
};

