#include "pch.h"
#include "Killfeed.h"

D2D1_RECT_F Killfeed::calculatePosition(float width, float left, int row)
{
	return D2D1::RectF(
		left, 
		this->m_gridPosition.getAbsolutePosition().m_top + (row * m_height),
		left + width,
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
	// Create objects and place them out correctly based on the amount currently in the killfeed
	std::shared_ptr<TextFormat> textFormat = std::make_shared<TextFormat>(L"Blogger Sans", 24.0f);
	textFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_TRAILING);
	int row = (int)this->m_killfeed.size();
	//row = 0;
	Kill killEvent;
	D2D1_RECT_F positon = calculatePosition((murderName.length() * m_fontSize), this->m_gridPosition.getAbsolutePosition().m_left, row);
	killEvent.murder = std::make_shared<Text>(GridPosition(positon.left, positon.right, positon.top, positon.bottom), textFormat, murderName);

	positon = calculatePosition(this->m_height, positon.right, row);
	killEvent.weapon = std::make_shared<SVGLoader>(GridPosition(positon.left, positon.right, positon.top, positon.bottom), weaponImageFile);

	positon = calculatePosition(this->m_height, positon.right, row);
	killEvent.arrow = std::make_shared<SVGLoader>(GridPosition(positon.left, positon.right, positon.top, positon.bottom), L"killfeedArrow.svg");

	positon = calculatePosition((victimName.length() * m_fontSize), positon.right, row);
	killEvent.victim = std::make_shared<Text>(GridPosition(positon.left, positon.right, positon.top, positon.bottom), textFormat, victimName);

	positon = calculatePosition(positon.right - this->m_gridPosition.getAbsolutePosition().m_left, this->m_gridPosition.getAbsolutePosition().m_left, row);
	killEvent.background = std::make_shared<PlainSquare>(GridPosition(positon.left, positon.right, positon.top, positon.bottom));
	killEvent.background->setColor(0x2e222f);
	killEvent.background->setOpacity(0.5f);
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
			//it->victim->setColor(0xe83b3b, 1.0f);
		}
		else
		{
			D2D1_RECT_F positon = calculatePosition((it->murder->getText().length() * m_fontSize), this->m_gridPosition.getAbsolutePosition().m_left, counter);
			it->murder->setAbsolutePosition(positon.left, positon.right, positon.top, positon.bottom);
			it->murder->update();

			positon = calculatePosition(this->m_height, positon.right, counter);
			it->weapon->setAbsolutePosition(positon.left, positon.right, positon.top, positon.bottom);

			positon = calculatePosition(this->m_height, positon.right, counter);
			it->arrow->setAbsolutePosition(positon.left, positon.right, positon.top, positon.bottom);

			positon = calculatePosition((it->murder->getText().length() * m_fontSize), positon.right, counter);
			it->victim->setAbsolutePosition(positon.left, positon.right, positon.top, positon.bottom);

			positon = calculatePosition(positon.right - this->m_gridPosition.getAbsolutePosition().m_left, this->m_gridPosition.getAbsolutePosition().m_left, counter);
			it->background->setAbsolutePosition(positon.left, positon.right, positon.top, positon.bottom);
			++counter;
			++it;
		}
	}
}

//for (std::vector<Kill>::iterator it = this->m_killfeed.begin(); it != this->m_killfeed.end();)
//{
//	++it;
//}
