#include "pch.h"
#include "_UIWidgets.h"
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
D2D1_RECT_F Killfeed::calculatePlayerPosition(D2D1_RECT_F murderPosition, D2D1_RECT_F victimPosition, UpdateKillfeedEvent::WhoIsPlayer whoIsPlayer, int row)
{
	if (whoIsPlayer == UpdateKillfeedEvent::WhoIsPlayer::None)
		return {};

	D2D1_RECT_F	playerBackgroundPosition{};
	if (whoIsPlayer == UpdateKillfeedEvent::WhoIsPlayer::Both)
	{
		playerBackgroundPosition = calculatePosition(victimPosition.right - murderPosition.left, victimPosition.right, row);
	}
	else
	{
		D2D1_RECT_F playerPosition = (whoIsPlayer == UpdateKillfeedEvent::WhoIsPlayer::Victim) ? victimPosition : murderPosition;
		playerBackgroundPosition = calculatePosition(playerPosition.right - playerPosition.left, playerPosition.right, row);
	}
	return playerBackgroundPosition;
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
		killItem.backgroundPlayer->render(transform);
		killItem.murder->render(transform);
		killItem.weapon->render(transform);
		killItem.arrow->render(transform);
		killItem.victim->render(transform);
	}
}

Killfeed::Killfeed(GridPosition position) noexcept
{
	setGridPosition(position);
}

void Killfeed::addKill(KillFeedInput input)
{
	// Get rid of spaces in order to calculate text width
	std::wstring noSpaceVictim = input.victimName;
	std::wstring noSpaceMurder = input.murderName;
	std::replace(noSpaceVictim.begin(), noSpaceVictim.end(), ' ', '^');
	std::replace(noSpaceMurder.begin(), noSpaceMurder.end(), ' ', '^');

	// Create objects and place them out correctly based on the amount currently in the killfeed
	std::shared_ptr<TextFormat> textFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 24.0f);
	textFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
	int row = (int)m_killfeed.size();

	// Currently we construct a kill from right to left as killItem is positioned on the right side of the screen
	Kill killEvent;

	// The victim
	killEvent.victim = std::make_shared<Text>(GridPosition(), textFormat, noSpaceVictim);
	float width = 0.0f;
	killEvent.victim->getTextLayout()->DetermineMinWidth(&width);
	killEvent.victim->setText(input.victimName);
	killEvent.victim->setColor(input.victimColor);
	width = width + m_textPadding * 2.0f;
	D2D1_RECT_F victimPosition = calculatePosition(width, m_gridPosition.getAbsolutePosition().m_right, row);
	killEvent.victim->setAbsolutePosition(victimPosition);

	// The arrow
	D2D1_RECT_F arrowPosition = calculatePosition(m_height, victimPosition.left, row);
	killEvent.arrow = std::make_shared<SVGLoader>(arrowPosition, L"killfeedArrow.svg");

	// The weapon
	D2D1_RECT_F weaponPosition = calculatePosition(m_height, arrowPosition.left, row);
	killEvent.weapon = std::make_shared<SVGLoader>(weaponPosition, input.weaponImageFile);

	// The murder
	killEvent.murder = std::make_shared<Text>(GridPosition(), textFormat, noSpaceMurder);
	killEvent.murder->getTextLayout()->DetermineMinWidth(&width);
	killEvent.murder->setText(input.murderName);
	killEvent.murder->setColor(input.murderColor);

	width = width + m_textPadding * 2.0f;
	D2D1_RECT_F murderPosition = calculatePosition(width, weaponPosition.left, row);
	killEvent.murder->setAbsolutePosition(murderPosition);

	// The background
	D2D1_RECT_F backgroundPosition = calculatePosition(victimPosition.right - murderPosition.left, victimPosition.right, row);
	killEvent.background = std::make_shared<PlainSquare>(backgroundPosition);
	killEvent.background->setColor(0x2e222f);
	killEvent.background->setOpacity(0.75f);
	killEvent.background->toggleOutline(false);


	// Is player part of kill?
	if (input.isPlayer != UpdateKillfeedEvent::WhoIsPlayer::None)
	{
		D2D1_RECT_F backgroundPlayerPosition = calculatePlayerPosition(murderPosition, victimPosition, input.isPlayer, row);
		killEvent.backgroundPlayer = std::make_shared<PlainSquare>(backgroundPlayerPosition);
		killEvent.backgroundPlayer->setColor(0xaaaaaa);
		killEvent.backgroundPlayer->setOpacity(0.75f);
		killEvent.backgroundPlayer->toggleOutline(true);
		killEvent.isPlayer = input.isPlayer;
	}
	else
	{
		killEvent.backgroundPlayer = std::make_shared<PlainSquare>();
		killEvent.backgroundPlayer->setOpacity(0.f);
	}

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
		D2D1_RECT_F victimPosition = calculatePosition(killItem.victim->getAbsolutePositon().m_width, m_gridPosition.getAbsolutePosition().m_right, counter);
		killItem.victim->setAbsolutePosition(victimPosition);

		D2D1_RECT_F arrowPosition = calculatePosition(m_height, victimPosition.left, counter);
		killItem.arrow->setAbsolutePosition(arrowPosition);

		D2D1_RECT_F weaponPosition = calculatePosition(m_height, arrowPosition.left, counter);
		killItem.weapon->setAbsolutePosition(weaponPosition);

		D2D1_RECT_F murderPosition = calculatePosition(killItem.murder->getAbsolutePositon().m_width, weaponPosition.left, counter);
		killItem.murder->setAbsolutePosition(murderPosition);

		D2D1_RECT_F backgroundPosition = calculatePosition(victimPosition.right - murderPosition.left, victimPosition.right, counter);
		killItem.background->setAbsolutePosition(backgroundPosition);

		D2D1_RECT_F backgroundPlayerPosition = calculatePlayerPosition(murderPosition, victimPosition, killItem.isPlayer, counter);
		killItem.backgroundPlayer->setAbsolutePosition(backgroundPlayerPosition);
		++counter;
	}
}
