#include "pch.h"
#include "Killfeed.h"

D2D1_RECT_F Killfeed::calculatePosition(float width, float right, int row)
{
	return D2D1::RectF(
		right - width,
		m_gridPosition.getAbsolutePosition().m_top + (row * m_height),
		right,
		m_gridPosition.getAbsolutePosition().m_top + (row * m_height) + m_height
	);
}

void Killfeed::scale()
{
	//Will be done at a later stage
}

void Killfeed::update()
{
	// Change position will be done later
}

void Killfeed::draw(const D2D1::Matrix3x2F& transform)
{
	for (Kill& killItem : m_killfeed)
	{
		killItem.background->render(transform);
		killItem.murder->render(transform);
		killItem.weapon->render(transform);
		killItem.arrow->render(transform);
		killItem.victim->render(transform);
	}
}

Killfeed::Killfeed(GridPosition position) noexcept
{
	m_gridPosition = position;
}

void Killfeed::addKill(std::wstring murderName, Color murderColor, std::wstring weaponImageFile, std::wstring victimName, Color victimColor)
{
	// Get rid of spaces in order to calculate text width
	std::wstring noSpaceVictim = victimName;
	std::wstring noSpaceMurder = murderName;
	std::replace(noSpaceVictim.begin(), noSpaceVictim.end(), ' ', '^');
	std::replace(noSpaceMurder.begin(), noSpaceMurder.end(), ' ', '^');

	// Create objects and place them out correctly based on the amount currently in the killfeed
	std::shared_ptr<TextFormat> textFormat = std::make_shared<TextFormat>(L"Blogger Sans", 24.0f);
	textFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
	int row = (int)m_killfeed.size();

	// Currently we construct a kill from right to left as killItem is positioned on the right side of the screen
	Kill killEvent;
	
	// The victim
	killEvent.victim = std::make_shared<Text>(GridPosition(), textFormat, noSpaceVictim);
	float width = 0.0f;
	killEvent.victim->getTextLayout()->DetermineMinWidth(&width);
	killEvent.victim->setText(victimName);
	killEvent.victim->setColor(victimColor);
	width = width + m_textPadding * 2.0f;
	D2D1_RECT_F victimPositon = calculatePosition(width, m_gridPosition.getAbsolutePosition().m_right, row);
	killEvent.victim->setAbsolutePosition(victimPositon);

	// The arrow
	D2D1_RECT_F arrowPositon = calculatePosition(m_height, victimPositon.left, row);
	killEvent.arrow = std::make_shared<SVGLoader>(arrowPositon, L"killfeedArrow.svg");

	// The weapon
	D2D1_RECT_F weaponPositon = calculatePosition(m_height, arrowPositon.left, row);
	killEvent.weapon = std::make_shared<SVGLoader>(weaponPositon, weaponImageFile);

	// The murder
	killEvent.murder = std::make_shared<Text>(GridPosition(), textFormat, noSpaceMurder);
	killEvent.murder->getTextLayout()->DetermineMinWidth(&width);
	killEvent.murder->setText(murderName);
	killEvent.murder->setColor(murderColor);

	width = width + m_textPadding * 2.0f;
	D2D1_RECT_F murderPositon = calculatePosition(width, weaponPositon.left, row);
	killEvent.murder->setAbsolutePosition(murderPositon);

	// The background
	D2D1_RECT_F backgroundPositon = calculatePosition(victimPositon.right - murderPositon.left, victimPositon.right, row);
	killEvent.background = std::make_shared<PlainSquare>(backgroundPositon);
	killEvent.background->setColor(0x2e222f);
	killEvent.background->setOpacity(0.75f);
	killEvent.background->toggleOutline(false);

	m_killfeed.push_back(killEvent);
}

void Killfeed::updateKillfeed(double dt)
{
	//Update the time for all objects
	auto decrementTimeLeft = [increment = 5.0f * (float)dt](float& timeLeft)
		{
			timeLeft -= increment;
		};
	std::ranges::for_each(m_killfeed, decrementTimeLeft, &Killfeed::Kill::timeLeft);

	auto noTimeLeft = [](const Killfeed::Kill& killItem) {return killItem.timeLeft <= 0; };
	m_killfeed.remove_if(noTimeLeft);

	int counter = 0;
	for (Killfeed::Kill& killItem : m_killfeed)
	{
		// Update positions of the killfeed
		D2D1_RECT_F victimPositon = calculatePosition(killItem.victim->getAbsolutePositon().m_width, m_gridPosition.getAbsolutePosition().m_right, counter);
		killItem.victim->setAbsolutePosition(victimPositon);

		D2D1_RECT_F arrowPositon = calculatePosition(m_height, victimPositon.left, counter);
		killItem.arrow->setAbsolutePosition(arrowPositon);

		D2D1_RECT_F weaponPositon = calculatePosition(m_height, arrowPositon.left, counter);
		killItem.weapon->setAbsolutePosition(weaponPositon);

		D2D1_RECT_F murderPositon = calculatePosition(killItem.murder->getAbsolutePositon().m_width, weaponPositon.left, counter);
		killItem.murder->setAbsolutePosition(murderPositon);
		killItem.background->setAbsolutePosition(murderPositon);

		D2D1_RECT_F backgroundPositon = calculatePosition(victimPositon.right - murderPositon.left, victimPositon.right, counter);
		killItem.background->setAbsolutePosition(backgroundPositon);
		++counter;
	}
}
