#pragma once
#include "Widgets/UIComponent.h"
#include "Widgets/SVGLoader.h"
#include "Widgets/Text.h"

class Killfeed : public UIComponent
{
private:
	//TODO: add player color later
	struct Kill {
		std::shared_ptr<Text> murder;
		std::shared_ptr<SVGLoader> weapon;
		std::shared_ptr<SVGLoader> arrow;
		std::shared_ptr<Text> victim;
		float timeLeft = 25.0f;
	};

	std::vector<Kill> m_kills;
	float m_visability = 25.0f;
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
	void render() override;
};