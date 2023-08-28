#pragma once

static UINT32 rgbToUINT32(float r, float g, float b) {
	return (int(r * 255) << 16) + (int(g * 255) << 8) + (int(b * 255) << 0);
}
static float3 UINT32ToRGB(UINT32 uIntCol) {
	float3 rgbCol;
	rgbCol.x = (float)((uIntCol >> 16) & 0xff) / 255.f;
	rgbCol.y = (float)((uIntCol >> 8)  & 0xff) / 255.f;
	rgbCol.z = (float)((uIntCol >> 0)  & 0xff) / 255.f;
	return rgbCol;
}

// In majority of the objects there will exist a base color, hover color and click color. 
// To make widgets less cluttered these classes and structs will manage all of the color storage.
struct Color
{
	UINT32 m_color;
	float m_opacity;
	float3 getRGB() const {
		return UINT32ToRGB(m_color);
	}
	float4 getRGBA() const {
		float3 col = UINT32ToRGB(m_color);
		return float4(col.x, col.y, col.z, m_opacity);
	}
	Color(UINT32 color = 0xffffff, float opacity = 1.0f)
	{
		m_color = color;
		m_opacity = opacity;
	}
	Color(D2D1_COLOR_F color) {
		m_color = rgbToUINT32(color.r, color.g, color.b);
		m_opacity = color.a;
	}
	Color(float3 color, float opacity) {
		m_color = rgbToUINT32(color.x, color.y, color.z);
		m_opacity = opacity;
	}
	Color(float4 color) {
		m_color = rgbToUINT32(color.x, color.y, color.z);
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

