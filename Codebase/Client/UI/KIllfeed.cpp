#include "pch.h"
#include "Killfeed.h"

void Killfeed::scale()
{
	//Will be done at a later stage
}

void Killfeed::update()
{
	// Change position, will be done later
}

void Killfeed::draw()
{
	for (size_t i = 0; i < this->m_killfeedSize; i++)
	{
		this->m_kills.at(i).murder.draw();
		this->m_kills.at(i).weapon.draw();
		this->m_kills.at(i).victim.draw();
	}
}

Killfeed::Killfeed(GridPosition position) noexcept
{
}

void Killfeed::addKill(std::wstring murderName, std::wstring weaponImageFile, std::wstring victimName)
{
	// Create objects and place them out correctly based on the amount of the list
	Text murder = Text();
	SVGLoader weapon = SVGLoader();
	Text victim = Text();


	this->m_kills.push_back(Kill(this->m_visability.y, murder, weapon, victim));
}

void Killfeed::updateKillfeed(double dt)
{
}
