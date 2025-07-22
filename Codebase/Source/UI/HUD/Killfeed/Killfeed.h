#pragma once
#include "UIComponent.h"
#include "SVGLoader.h"
#include "Text.h"
#include "PlainSquare.h"

class Killfeed : public UIComponent
{
private:
	struct Kill {
		std::shared_ptr<Text> murder;
		std::shared_ptr<SVGLoader> weapon;
		std::shared_ptr<SVGLoader> arrow;
		std::shared_ptr<Text> victim;
		std::shared_ptr<PlainSquare> background;
		std::shared_ptr<PlainSquare> backgroundPlayer;
		float timeLeft = 25.0f;
		UpdateKillfeedEvent::WhoIsPlayer isPlayer;
	};

	std::list<Kill> m_killfeed;
	const float m_visability = 5.0f;
	const float m_height = 30.0f;
	const float m_fontSize = 24.0f;
	const float m_textPadding = 10.0f;
	const float m_maxNameAreaWidth = 200.0f;

	int m_killCounter = 0;

	D2D1_RECT_F calculatePosition(float width, float left, int row);
	D2D1_RECT_F calculatePlayerPosition(D2D1_RECT_F murderPosition, D2D1_RECT_F victimPosition, UpdateKillfeedEvent::WhoIsPlayer whoIsPlayer, int row);

	void scale() override;
	void update() override;
	void draw(const D2D1::Matrix3x2F& transform) override;
public:
	struct KillFeedInput
	{
		std::wstring murderName;
		Color murderColor;
		std::wstring weaponImageFile;
		std::wstring victimName;
		Color victimColor;
		UpdateKillfeedEvent::WhoIsPlayer isPlayer;
	};
	Killfeed(GridPosition position) noexcept;
	virtual ~Killfeed() = default;

	void addKill(KillFeedInput input);
	void updateKillfeed(double dt);
};