#include "pch.h"
#include "Killfeed.h"

void Killfeed::scale()
{
	//Will be done at a later stage
}

void Killfeed::update()
{
	// Change position will be done later
}

void Killfeed::draw()
{
	for (std::vector<Kill>::iterator it = this->m_kills.begin(); it != this->m_kills.end();)
	{
		it->murder.draw();
		it->weapon.draw();
		it->arrow.draw();
		it->victim.draw();

		++it;
	}
}

Killfeed::Killfeed(GridPosition position) noexcept
{
	this->m_gridPosition = position;
}

void Killfeed::addKill(std::wstring murderName, std::wstring weaponImageFile, std::wstring victimName)
{
	// Create objects and place them out correctly based on the amount of the list
	std::shared_ptr<TextFormat> textFormat = std::make_shared<TextFormat>(L"Blogger Sans", 11.0f);
	D2D1_RECT_F position;
	Text murder;
	SVGLoader weapon;
	SVGLoader arrow;
	Text victim;

	murder.setFormat(textFormat);
	murder.setText(murderName);
	//murder.setAbsolutePosition();
	//SVGLoader weapon = SVGLoader(GridPosition(GRID_X::X2, GRID_Y(this->m_kills.size()), width, height, this->m_gridPosition.getGridPositionType()), weaponImageFile);
	//SVGLoader arrow = SVGLoader(GridPosition(GRID_X::X3, GRID_Y(this->m_kills.size()), width, height, this->m_gridPosition.getGridPositionType()), L"killfeedArrow.svg");
	////Text victim = Text(GridPosition(GRID_X::X4, GRID_Y(this->m_kills.size()), width, height, this->m_gridPosition.getGridPositionType()), textFormat, victimName);


	//this->m_kills.push_back(Kill(this->m_visability, murder, weapon, arrow, victim));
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
		it->timeLeft = it->timeLeft - (float)dt;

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
		for (std::vector<Kill>::iterator it = this->m_kills.begin(); it != this->m_kills.end();)
		{
			//it->murder.setAbsolutePosition();
			//it->weapon.setAbsolutePosition();
			//it->arrow.setAbsolutePosition();
			//it->victim.setAbsolutePosition();
			++it;
		}
	}
}
