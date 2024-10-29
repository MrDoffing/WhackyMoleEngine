#pragma once
#include "UIComponent.h"
#include "SVGLoader.h"
#include "Text.h"
#include "PlainSquare.h"

class Killfeed : public UIComponent
{
private:
	//TODO: add player color later
	struct Kill {
		std::shared_ptr<Text> murder;
		std::shared_ptr<SVGLoader> weapon;
		std::shared_ptr<SVGLoader> arrow;
		std::shared_ptr<Text> victim;
		std::shared_ptr<PlainSquare> background;
		float timeLeft = 25.0f;
	};

	std::list<Kill> m_killfeed;
	float m_visability = 5.0f;
	float m_height = 30.0f;
	float m_fontSize = 15.0f;
	float m_textPadding = 10.0f;

	D2D1_RECT_F calculatePosition(float width, float left, int row);
	void scale() override;
	void update() override;
	void draw(const D2D1::Matrix3x2F& transform) override;
public:
	Killfeed(GridPosition position) noexcept;
	virtual ~Killfeed() = default;

	void addKill(std::wstring murderName, Color murderColor, std::wstring weaponImageFile, std::wstring victimName, Color victimColor);
	void updateKillfeed(double dt);
};