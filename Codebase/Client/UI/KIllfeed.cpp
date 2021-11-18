#include "pch.h"
#include "Killfeed.h"

D2D1_RECT_F Killfeed::calculatePosition(float width, float left, int row)
{
	return D2D1::RectF(
		left, 
		this->m_gridPosition.getAbsolutePosition().m_top + (this->m_kills.size() * height),
		left + width,
		this->m_gridPosition.getAbsolutePosition().m_top + (this->m_kills.size() * height) + height
	);
}

void Killfeed::scale()
{
	//Will be done at a later stage
}

void Killfeed::render()
{
	for (std::vector<Kill>::iterator it = this->m_kills.begin(); it != this->m_kills.end();)
	{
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
	std::shared_ptr<TextFormat> textFormat = std::make_shared<TextFormat>(L"Blogger Sans", 25.0f);
	Kill killEvent;
	D2D1_RECT_F positon = calculatePosition((murderName.size() * 11.0f), this->m_gridPosition.getAbsolutePosition().m_left, (int)this->m_kills.size());
	killEvent.murder = std::make_shared<Text>(GridPosition(positon.left, positon.right, positon.top, positon.bottom), textFormat, murderName);

	positon = calculatePosition(this->height, positon.right, (int)this->m_kills.size());
	killEvent.weapon = std::make_shared<SVGLoader>(GridPosition(positon.left, positon.right, positon.top, positon.bottom), weaponImageFile);

	positon = calculatePosition(this->height, positon.right, (int)this->m_kills.size());
	killEvent.arrow = std::make_shared<SVGLoader>(GridPosition(positon.left, positon.right, positon.top, positon.bottom), L"killfeedArrow.svg");

	positon = calculatePosition((victimName.size() * 11.0f), positon.right, (int)this->m_kills.size());
	killEvent.victim = std::make_shared<Text>(GridPosition(positon.left, positon.right, positon.top, positon.bottom), textFormat, victimName);


	this->m_kills.push_back(killEvent);
}

void Killfeed::updateKillfeed(double dt)
{
	//Update the time for all objects
	bool removed = false;
	for (size_t i = 0; i < this->m_kills.size(); i++)
	{
		this->m_kills.at(i).timeLeft = this->m_kills.at(i).timeLeft - (float)dt;
	}

	for (std::vector<Kill>::iterator it = this->m_kills.begin(); it != this->m_kills.end();)
	{
		// Count down the timer for each object
		it->timeLeft = it->timeLeft - (5.0f * (float)dt);

		// If timer reaches 0, remove object
		if (it->timeLeft <= 0)
		{
			it = this->m_kills.erase(it);
			removed = true;
		}
		else
		{
			++it;
		}
	}

	//If an object was removed, update position of all other objects
	if(removed)
	{
		int counter = 0;
		for (std::vector<Kill>::iterator it = this->m_kills.begin(); it != this->m_kills.end();)
		{
			D2D1_RECT_F positon = calculatePosition((it->murder->getText().size() * 11.0f), this->m_gridPosition.getAbsolutePosition().m_left, counter);
			it->murder->setAbsolutePosition(positon.left, positon.right, positon.top, positon.bottom);
			it->murder->update();

			positon = calculatePosition(this->height, positon.right, counter);
			it->weapon->setAbsolutePosition(positon.left, positon.right, positon.top, positon.bottom);

			positon = calculatePosition(this->height, positon.right, counter);
			it->arrow->setAbsolutePosition(positon.left, positon.right, positon.top, positon.bottom);

			positon = calculatePosition((it->murder->getText().size() * 11.0f), positon.right, counter);
			it->victim->setAbsolutePosition(positon.left, positon.right, positon.top, positon.bottom);
			++it;
		}
	}
}
