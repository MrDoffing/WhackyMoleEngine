
// In majority of the objects there will exist a base color, hover color and click color. 
// To make widgets less cluttered these classes and structs will manage all of the color storage.
struct Color
{
	UINT32 m_color;
	float m_opacity;
	Color(UINT32 color = 0xffffff, float opacity = 0.25f)
	{
		m_color = color;
		m_opacity = opacity;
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

