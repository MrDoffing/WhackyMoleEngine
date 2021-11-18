#pragma once
#include "Widgets/UIComponent.h"
#include "Widgets/SVGLoader.h"
#include "Widgets/Text.h"

class Killfeed : public UIComponent
{
private:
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
	int m_killfeedSize = 4;										// Amount of kills allowed to be on the screen at the same time
	D2D1_POINT_2F m_visability = D2D1::Point2F(0.5f, 5.0f);		// Min and Max amount a kill can be visible in the killfeed

	void scale() override;
	void update() override;
	void draw() override;
public:
	Killfeed(GridPosition position) noexcept;
	virtual ~Killfeed() = default;

	void addKill(std::wstring murderName, std::wstring weaponImageFile, std::wstring victimName);
	void updateKillfeed(double dt);
};