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

// Reference: https://stackoverflow.com/questions/3018313/algorithm-to-convert-rgb-to-hsv-and-hsv-to-rgb-in-range-0-255-for-both
// Source doesn't specify any copyright.
/* RGB to HSV converter
* HSV parameters:
* Hue        => [0, 360] (represented in angles)
* Saturation => [0, 1]
* Value      => [0, 1]
* 
* RGB parameters:
* Red   => [0, 1]
* Green => [0, 1]
* Blue  => [0, 1]
*/
static float3 rgb2hsv(float3 in)
{
    float3 out;
    float min, max, delta;

    min = in.x < in.y ? in.x : in.y;
    min = min < in.z ? min : in.z;

    max = in.x > in.y ? in.x : in.y;
    max = max > in.z ? max : in.z;

    out.z = max;                                // v
    delta = max - min;
    if (delta < 0.00001f)
    {
        out.y = 0.0f;
        out.x = 0.0f; // undefined, maybe nan?
        return out;
    }
    if (max > 0.0f) { // NOTE: if Max is == 0, this divide would cause a crash
        out.y = (delta / max);                  // s
    }
    else {
        // if max is 0, then r = g = b = 0              
        // s = 0, h is undefined
        out.y = 0.0f;
        out.x = NAN;                            // its now undefined
        return out;
    }
    if (in.x >= max)                           // > is bogus, just keeps compilor happy
        out.x = (in.y - in.z) / delta;        // between yellow & magenta
    else
        if (in.y >= max)
            out.x = 2.0f + (in.z - in.x) / delta;  // between cyan & yellow
        else
            out.x = 4.0f + (in.x - in.y) / delta;  // between magenta & cyan

    out.x *= 60.0f;                              // degrees

    if (out.x < 0.0f)
        out.x += 360.0f;

    return out;
}

// Reference: https://stackoverflow.com/questions/3018313/algorithm-to-convert-rgb-to-hsv-and-hsv-to-rgb-in-range-0-255-for-both
// Source doesn't specify any copyright.
/* HSV to RGB converted
* HSV parameters:
* Hue        => [0, 360] (represented in angles)
* Saturation => [0, 1]
* Value      => [0, 1]
*
* RGB parameters:
* Red   => [0, 1]
* Green => [0, 1]
* Blue  => [0, 1]
*/
static float3 hsv2rgb(float3 in)
{
    float hh, p, q, t, ff;
    long i;
    float3 out;

    if (in.y <= 0.0f) {       // < is bogus, just shuts up warnings
        out.x = in.z;
        out.y = in.z;
        out.z = in.z;
        return out;
    }
    hh = in.x;
    if (hh >= 360.0f) hh = 0.0f;
    hh /= 60.0f;
    i = (long)hh;
    ff = hh - i;
    p = in.z * (1.0f - in.y);
    q = in.z * (1.0f - (in.y * ff));
    t = in.z * (1.0f - (in.y * (1.0f - ff)));

    switch (i) {
    case 0:
        out.x = in.z;
        out.y = t;
        out.z = p;
        break;
    case 1:
        out.x = q;
        out.y = in.z;
        out.z = p;
        break;
    case 2:
        out.x = p;
        out.y = in.z;
        out.z = t;
        break;

    case 3:
        out.x = p;
        out.y = q;
        out.z = in.z;
        break;
    case 4:
        out.x = t;
        out.y = p;
        out.z = in.z;
        break;
    case 5:
    default:
        out.x = in.z;
        out.y = p;
        out.z = q;
        break;
    }
    return out;
}

// Both for UI but also the game in general it would be easier if we stick to the color class so we can support multiple formats across the whole 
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
    float getOpacity() const {
        return m_opacity;
    }
	Color(UINT32 color = 0xffffff, float opacity = 1.0f)
	{
		m_color = color;
		m_opacity = opacity;
	}
    Color(float red, float green, float blue, float opacity = 1.f) {
        m_color = rgbToUINT32(red, green, blue);
        m_opacity = opacity;
    }
	Color(D2D1_COLOR_F color) {
		m_color = rgbToUINT32(color.r, color.g, color.b);
		m_opacity = color.a;
	}
	Color(float3 RGB, float opacity = 1.f) {
		m_color = rgbToUINT32(RGB.x, RGB.y, RGB.z);
		m_opacity = opacity;
	}
	Color(float4 RGBO) {
		m_color = rgbToUINT32(RGBO.x, RGBO.y, RGBO.z);
		m_opacity = RGBO.w;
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

