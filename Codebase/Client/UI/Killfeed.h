#pragma once
#include "Widgets/UIComponent.h"
#include "Widgets/SVGLoader.h"
#include "Widgets/Text.h"

class Killfeed : public UIComponent
{
private:
	//TODO: add player color later
	struct Kill {
		Text murder;
		SVGLoader weapon;
		SVGLoader arrow;
		Text victim;
		float timeLeft;

		Kill(float time = 5.0f, Text murder = Text(), SVGLoader weapon = SVGLoader(), SVGLoader arrow = SVGLoader(), Text victim = Text())
		{
			timeLeft = time;
			murder = murder;
			weapon = weapon;
			arrow = arrow;
			victim = victim;
		};
	};

	std::vector<Kill> m_kills;
	float m_visability = 1.0f;
	float height = 30.0f;

	D2D1_RECT_F calculatePosition(float width, float left, int row);
	void scale() override;
	void update() override;
	void draw() override;
public:
	Killfeed(GridPosition position) noexcept;
	virtual ~Killfeed() = default;

	void addKill(std::wstring murderName, std::wstring weaponImageFile, std::wstring victimName);
	void updateKillfeed(double dt);
};