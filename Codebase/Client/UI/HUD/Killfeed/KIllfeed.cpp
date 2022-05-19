#include "pch.h"
#include "Killfeed.h"

D2D1_RECT_F Killfeed::calculatePosition(float width, float right, int row)
{
	return D2D1::RectF(
		right - width, 
		this->m_gridPosition.getAbsolutePosition().m_top + (row * m_height),
		right,
		this->m_gridPosition.getAbsolutePosition().m_top + (row * m_height) + m_height
	);
}

void Killfeed::scale()
{
	//Will be done at a later stage
}

void Killfeed::render()
{
	for (std::list<Kill>::iterator it = this->m_killfeed.begin(); it != this->m_killfeed.end();)
	{
		it->background->draw();
		it->murder->draw();
		it->weapon->render();
		it->arrow->render();
		it->victim->draw();

		++it;
	}
}

void Killfeed::update()
{
	// Change position will be done later
}

void Killfeed::draw()
{
	// Because of SVG:S we are overiding the render function instead
}

Killfeed::Killfeed(GridPosition position) noexcept
{
	this->m_gridPosition = position;
}

void Killfeed::addKill(std::wstring murderName, std::wstring weaponImageFile, std::wstring victimName)
{
	// Get rid of spaces in order to calculate text width
	std::wstring noSpaceVictim = victimName;
	std::wstring noSpaceMurder = murderName;
	std::replace(noSpaceVictim.begin(), noSpaceVictim.end(), ' ', '^');
	std::replace(noSpaceMurder.begin(), noSpaceMurder.end(), ' ', '^');

	// Create objects and place them out correctly based on the amount currently in the killfeed
	std::shared_ptr<TextFormat> textFormat = std::make_shared<TextFormat>(L"Blogger Sans", 24.0f);
	textFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
	int row = (int)this->m_killfeed.size();

	// Currently we construct a kill from right to left as it is positioned on the right side of the screen
	Kill killEvent;

	// The victim
	killEvent.victim = std::make_shared<Text>(GridPosition(), textFormat, noSpaceVictim);
	float width = 0.0f;
	killEvent.victim->getTextLayout()->DetermineMinWidth(&width);
	killEvent.victim->setText(victimName);
	width = width + this->m_textPadding * 2.0f;
	D2D1_RECT_F victimPositon = calculatePosition(width, this->m_gridPosition.getAbsolutePosition().m_right, row);
	killEvent.victim->setAbsolutePosition(victimPositon);

	// The arrow
	D2D1_RECT_F arrowPositon = calculatePosition(this->m_height, victimPositon.left, row);
	killEvent.arrow = std::make_shared<SVGLoader>(GridPosition(arrowPositon.left, arrowPositon.right, arrowPositon.top, arrowPositon.bottom), L"killfeedArrow.svg");

	// The weapon
	D2D1_RECT_F weaponPositon = calculatePosition(this->m_height, arrowPositon.left, row);
	killEvent.weapon = std::make_shared<SVGLoader>(GridPosition(weaponPositon.left, weaponPositon.right, weaponPositon.top, weaponPositon.bottom), weaponImageFile);

	// The murder
	killEvent.murder = std::make_shared<Text>(GridPosition(), textFormat, noSpaceMurder);
	killEvent.murder->getTextLayout()->DetermineMinWidth(&width);
	killEvent.murder->setText(murderName);
	width = width + this->m_textPadding * 2.0f;
	D2D1_RECT_F murderPositon = calculatePosition(width, weaponPositon.left, row);
	killEvent.murder->setAbsolutePosition(murderPositon);

	// The background
	D2D1_RECT_F backgroundPositon = calculatePosition(victimPositon.right - murderPositon.left, victimPositon.right, row);
	killEvent.background = std::make_shared<PlainSquare>(GridPosition(backgroundPositon.left, backgroundPositon.right, backgroundPositon.top, backgroundPositon.bottom));
	killEvent.background->setColor(0x2e222f);
	killEvent.background->setOpacity(0.75f);
	killEvent.background->toggleOutline(false);

	this->m_killfeed.push_back(killEvent);
}

void Killfeed::updateKillfeed(double dt)
{
	//Update the time for all objects
	int counter = 0;
	//Count down the timer for each object
	for (std::list<Kill>::iterator it = this->m_killfeed.begin(); it != this->m_killfeed.end();)
	{
		// Count down the timer for each object
		it->timeLeft = it->timeLeft - (5.0f * (float)dt);

		// If timer reaches 0, remove object (it shouldn't matter how many objects got removed, just that they got removed instead of counting up the counter?)
		if (it->timeLeft <= 0)
		{
			it = this->m_killfeed.erase(it);
		}
		else
		{
			// Update positions of the killfeed
			D2D1_RECT_F victimPositon = calculatePosition(it->victim->getAbsolutePositon().m_width, this->m_gridPosition.getAbsolutePosition().m_right, counter);
			it->victim->setAbsolutePosition(victimPositon);

			D2D1_RECT_F arrowPositon = calculatePosition(this->m_height, victimPositon.left, counter);
			it->arrow->setAbsolutePosition(arrowPositon);

			D2D1_RECT_F weaponPositon = calculatePosition(this->m_height, arrowPositon.left, counter);
			it->weapon->setAbsolutePosition(weaponPositon);

			D2D1_RECT_F murderPositon = calculatePosition(it->murder->getAbsolutePositon().m_width, weaponPositon.left, counter);
			it->murder->setAbsolutePosition(murderPositon);
			it->background->setAbsolutePosition(murderPositon);

			D2D1_RECT_F backgroundPositon = calculatePosition(victimPositon.right - murderPositon.left, victimPositon.right, counter);
			it->background->setAbsolutePosition(backgroundPositon);
			++counter;
			++it;
		}
	}
}
