#include "pch.h"
#include "PlayerInformation.h"
#include "Network.h"
#include "Controls.h"

void PlayerInformation::updateBackground()
{
	if (Controls::controlDown(Controls::SCOREBOARD) || m_scoreBoardInfo.size() <= 3)
	{
		// Show full leaderboard
		for (int i = 0; i < m_scoreBoardInfo.size(); i++)
		{
			float left = this->m_gridPosition.getAbsolutePosition().m_left + this->m_BlockWidth;
			float bottom = this->m_gridPosition.getAbsolutePosition().m_bottom - this->m_BlockHeight * (m_scoreBoardInfo.size() - 1 - i);
			float width = this->m_gridPosition.getAbsolutePosition().m_width * 0.6f;
			float height = this->m_BlockHeight;

			m_scoreBoardInfo.at(i).name.background = this->calculatePosition(left, bottom, width, height);

			left = this->m_scoreBoardInfo.at(i).name.background.right + this->m_offset;
			width = this->m_gridPosition.getAbsolutePosition().m_width * 0.25f;
			m_scoreBoardInfo.at(i).deposit.background = this->calculatePosition(left, bottom, width, height);

			left = this->m_scoreBoardInfo.at(i).deposit.background.right + this->m_offset;
			m_scoreBoardInfo.at(i).inventory.background = this->calculatePosition(left, bottom, width, height);

			left = this->m_scoreBoardInfo.at(i).inventory.background.right + this->m_offset;
			m_scoreBoardInfo.at(i).ping.background = this->calculatePosition(left, bottom, width, height);
		}
	}
	else
	{
		// Show yourself and one other person
		for (int i = 0; i < m_scoreBoardInfo.size(); i++)
		{
			int enemy = 0;
			if (m_playerIndex == 0 && m_scoreBoardInfo.size() > 1)
				enemy = 1;

			// Other person
			if (m_scoreBoardInfo.at(i).entryIndex == enemy)
			{
				float left = this->m_gridPosition.getAbsolutePosition().m_left + this->m_BlockWidth;
				float bottom = this->m_gridPosition.getAbsolutePosition().m_bottom - this->m_BlockHeight * (1 - enemy);
				float width = this->m_gridPosition.getAbsolutePosition().m_width * 0.6f;
				float height = this->m_BlockHeight;
				m_scoreBoardInfo.at(i).name.background = this->calculatePosition(left, bottom, width, height);

				left = this->m_scoreBoardInfo.at(i).name.background.right + this->m_offset;
				width = this->m_gridPosition.getAbsolutePosition().m_width * 0.25f;
				m_scoreBoardInfo.at(i).deposit.background = this->calculatePosition(left, bottom, width, height);

				left = this->m_scoreBoardInfo.at(i).deposit.background.right + this->m_offset;
				m_scoreBoardInfo.at(i).inventory.background = this->calculatePosition(left, bottom, width, height);
			}

			// Player
			if (m_scoreBoardInfo.at(i).entryIndex == m_playerIndex)
			{
				float left = this->m_gridPosition.getAbsolutePosition().m_left + this->m_BlockWidth;
				float bottom = this->m_gridPosition.getAbsolutePosition().m_bottom - this->m_BlockHeight * enemy;
				float width = this->m_gridPosition.getAbsolutePosition().m_width * 0.6f;
				float height = this->m_BlockHeight;
				m_scoreBoardInfo.at(i).name.background = this->calculatePosition(left, bottom, width, height);

				left = this->m_scoreBoardInfo.at(i).name.background.right + this->m_offset;
				width = this->m_gridPosition.getAbsolutePosition().m_width * 0.25f;
				m_scoreBoardInfo.at(i).deposit.background = this->calculatePosition(left, bottom, width, height);

				left = this->m_scoreBoardInfo.at(i).deposit.background.right + this->m_offset;
				m_scoreBoardInfo.at(i).inventory.background = this->calculatePosition(left, bottom, width, height);
			}
		}
	}
}

void PlayerInformation::updateBars()
{
	if (Controls::controlDown(Controls::SCOREBOARD) || m_scoreBoardInfo.size() <= 3)
	{
		// Show full leaderboard
		for (int i = 0; i < m_scoreBoardInfo.size(); i++)
		{
			// Bottom bar
			float left = this->m_gridPosition.getAbsolutePosition().m_left + this->m_BlockWidth;
			float bottom = this->m_gridPosition.getAbsolutePosition().m_bottom - this->m_BlockHeight * (m_scoreBoardInfo.size() - 1 - i);
			float width = this->m_gridPosition.getAbsolutePosition().m_width * 0.6f;
			float height = this->m_barHeight;
			m_scoreBoardInfo.at(i).name.bottomBar = this->calculatePosition(left, bottom, width, height);

			left = m_scoreBoardInfo.at(i).name.bottomBar.right + this->m_offset;
			width = this->m_gridPosition.getAbsolutePosition().m_width * 0.25f;
			m_scoreBoardInfo.at(i).inventory.bottomBar = this->calculatePosition(left, bottom, width, height);

			left = m_scoreBoardInfo.at(i).inventory.bottomBar.right + this->m_offset;
			m_scoreBoardInfo.at(i).deposit.bottomBar = this->calculatePosition(left, bottom, width, height);

			left = m_scoreBoardInfo.at(i).deposit.bottomBar.right + this->m_offset;
			m_scoreBoardInfo.at(i).ping.bottomBar = this->calculatePosition(left, bottom, width, height);

			// Top bar
			left = this->m_gridPosition.getAbsolutePosition().m_left + this->m_BlockWidth;
			bottom = this->m_gridPosition.getAbsolutePosition().m_bottom - this->m_BlockHeight * ((m_scoreBoardInfo.size() - 1 - i) + 1) + this->m_barHeight;
			width = this->m_gridPosition.getAbsolutePosition().m_width * 0.6f;
			m_scoreBoardInfo.at(i).name.topBar = this->calculatePosition(left, bottom, width, height);

			left = m_scoreBoardInfo.at(i).name.topBar.right + this->m_offset;
			width = this->m_gridPosition.getAbsolutePosition().m_width * 0.25f;
			m_scoreBoardInfo.at(i).inventory.topBar = this->calculatePosition(left, bottom, width, height);

			left = m_scoreBoardInfo.at(i).inventory.topBar.right + this->m_offset;
			m_scoreBoardInfo.at(i).deposit.topBar = this->calculatePosition(left, bottom, width, height);

			left = m_scoreBoardInfo.at(i).deposit.topBar.right + this->m_offset;
			m_scoreBoardInfo.at(i).ping.topBar = this->calculatePosition(left, bottom, width, height);
		}
	}
	else
	{
		// Show yourself and one other person
		for (int i = 0; i < m_scoreBoardInfo.size(); i++)
		{
			int enemy = 0;
			if (m_playerIndex == 0 && m_scoreBoardInfo.size() > 1)
				enemy = 1;

			// Other person
			if (m_scoreBoardInfo.at(i).entryIndex == enemy)
			{
				// Bottom bar
				float left = this->m_gridPosition.getAbsolutePosition().m_left + this->m_BlockWidth;
				float bottom = this->m_gridPosition.getAbsolutePosition().m_bottom - this->m_BlockHeight * (1 - enemy);
				float width = this->m_gridPosition.getAbsolutePosition().m_width * 0.6f;
				float height = this->m_barHeight;

				m_scoreBoardInfo.at(i).name.bottomBar = this->calculatePosition(left, bottom, width, height);

				left = m_scoreBoardInfo.at(i).name.bottomBar.right + this->m_offset;
				width = this->m_gridPosition.getAbsolutePosition().m_width * 0.25f;

				m_scoreBoardInfo.at(i).inventory.bottomBar = this->calculatePosition(left, bottom, width, height);

				left = m_scoreBoardInfo.at(i).inventory.bottomBar.right + this->m_offset;

				m_scoreBoardInfo.at(i).deposit.bottomBar = this->calculatePosition(left, bottom, width, height);

				// Top bar
				left = this->m_gridPosition.getAbsolutePosition().m_left + this->m_BlockWidth;
				bottom = this->m_gridPosition.getAbsolutePosition().m_bottom - this->m_BlockHeight * (2 - enemy) + this->m_barHeight;
				width = this->m_gridPosition.getAbsolutePosition().m_width * 0.6f;

				m_scoreBoardInfo.at(i).name.topBar = this->calculatePosition(left, bottom, width, height);

				left = m_scoreBoardInfo.at(i).name.topBar.right + this->m_offset;
				width = this->m_gridPosition.getAbsolutePosition().m_width * 0.25f;

				m_scoreBoardInfo.at(i).inventory.topBar = this->calculatePosition(left, bottom, width, height);

				left = m_scoreBoardInfo.at(i).inventory.topBar.right + this->m_offset;

				m_scoreBoardInfo.at(i).deposit.topBar = this->calculatePosition(left, bottom, width, height);
			}

			// Player
			if (m_scoreBoardInfo.at(i).entryIndex == m_playerIndex)
			{
				// Bottom bar
				float left = this->m_gridPosition.getAbsolutePosition().m_left + this->m_BlockWidth;
				float bottom = this->m_gridPosition.getAbsolutePosition().m_bottom - this->m_BlockHeight * enemy;
				float width = this->m_gridPosition.getAbsolutePosition().m_width * 0.6f;
				float height = this->m_barHeight;

				m_scoreBoardInfo.at(i).name.bottomBar = this->calculatePosition(left, bottom, width, height);

				left = m_scoreBoardInfo.at(i).name.bottomBar.right + this->m_offset;
				width = this->m_gridPosition.getAbsolutePosition().m_width * 0.25f;

				m_scoreBoardInfo.at(i).inventory.bottomBar = this->calculatePosition(left, bottom, width, height);

				left = m_scoreBoardInfo.at(i).inventory.bottomBar.right + this->m_offset;

				m_scoreBoardInfo.at(i).deposit.bottomBar = this->calculatePosition(left, bottom, width, height);

				// Top bar
				left = this->m_gridPosition.getAbsolutePosition().m_left + this->m_BlockWidth;
				bottom = this->m_gridPosition.getAbsolutePosition().m_bottom - this->m_BlockHeight * (1 + enemy) + this->m_barHeight;
				width = this->m_gridPosition.getAbsolutePosition().m_width * 0.6f;

				m_scoreBoardInfo.at(i).name.topBar = this->calculatePosition(left, bottom, width, height);

				left = m_scoreBoardInfo.at(i).name.topBar.right + this->m_offset;
				width = this->m_gridPosition.getAbsolutePosition().m_width * 0.25f;

				m_scoreBoardInfo.at(i).inventory.topBar = this->calculatePosition(left, bottom, width, height);

				left = m_scoreBoardInfo.at(i).inventory.topBar.right + this->m_offset;

				m_scoreBoardInfo.at(i).deposit.topBar = this->calculatePosition(left, bottom, width, height);
			}
		}
	}
}

void PlayerInformation::updateTextAndColor()
{
	float left = this->m_gridPosition.getAbsolutePosition().m_left;
	float width = this->m_BlockWidth;
	float height = this->m_BlockHeight;

	if (Controls::controlDown(Controls::SCOREBOARD) || m_scoreBoardInfo.size() <= 3)
	{
		// Show full leaderboard
		for (int i = 0; i < m_scoreBoardInfo.size(); i++)
		{
			float bottom = this->m_gridPosition.getAbsolutePosition().m_bottom - this->m_BlockHeight * (m_scoreBoardInfo.size() - 1 - i);

			m_scoreBoardInfo.at(i).colorItem = this->calculatePosition(left, bottom, width, height);

			m_scoreBoardInfo.at(i).name.item.setAbsolutePosition(m_scoreBoardInfo.at(i).name.background.left, m_scoreBoardInfo.at(i).name.background.right, m_scoreBoardInfo.at(i).name.background.top + this->m_padding, m_scoreBoardInfo.at(i).name.background.bottom - this->m_padding);
			m_scoreBoardInfo.at(i).deposit.item.setAbsolutePosition(m_scoreBoardInfo.at(i).deposit.background.left, m_scoreBoardInfo.at(i).deposit.background.right, m_scoreBoardInfo.at(i).deposit.background.top + this->m_padding, m_scoreBoardInfo.at(i).deposit.background.bottom - this->m_padding);
			m_scoreBoardInfo.at(i).inventory.item.setAbsolutePosition(m_scoreBoardInfo.at(i).inventory.background.left, m_scoreBoardInfo.at(i).inventory.background.right, m_scoreBoardInfo.at(i).inventory.background.top + this->m_padding, m_scoreBoardInfo.at(i).inventory.background.bottom - this->m_padding);
			m_scoreBoardInfo.at(i).ping.item.setAbsolutePosition(m_scoreBoardInfo.at(i).ping.background.left, m_scoreBoardInfo.at(i).ping.background.right, m_scoreBoardInfo.at(i).ping.background.top + this->m_padding, m_scoreBoardInfo.at(i).ping.background.bottom - this->m_padding);

			// Only show inventory change text for yourself
			if (m_scoreBoardInfo.at(i).entryIndex == m_playerIndex)
				m_pickUpText.setAbsolutePosition(m_scoreBoardInfo.at(i).inventory.background.left, m_scoreBoardInfo.at(i).inventory.background.right + 130.0f, m_scoreBoardInfo.at(i).inventory.background.top + this->m_padding, m_scoreBoardInfo.at(i).inventory.background.bottom - this->m_padding);
		}
	}
	else
	{
		// Show yourself and one other person
		for (int i = 0; i < m_scoreBoardInfo.size(); i++)
		{
			int enemy = 0;
			if (m_playerIndex == 0 && m_scoreBoardInfo.size() > 1)
				enemy = 1;

			// Other person
			if (m_scoreBoardInfo.at(i).entryIndex == enemy)
			{
				float bottom = this->m_gridPosition.getAbsolutePosition().m_bottom - this->m_BlockHeight * (1 - enemy);

				m_scoreBoardInfo.at(i).colorItem = this->calculatePosition(left, bottom, width, height);

				m_scoreBoardInfo.at(i).name.item.setAbsolutePosition(m_scoreBoardInfo.at(i).name.background.left, m_scoreBoardInfo.at(i).name.background.right, m_scoreBoardInfo.at(i).name.background.top + this->m_padding, m_scoreBoardInfo.at(i).name.background.bottom - this->m_padding);
				m_scoreBoardInfo.at(i).deposit.item.setAbsolutePosition(m_scoreBoardInfo.at(i).deposit.background.left, m_scoreBoardInfo.at(i).deposit.background.right, m_scoreBoardInfo.at(i).deposit.background.top + this->m_padding, m_scoreBoardInfo.at(i).deposit.background.bottom - this->m_padding);
				m_scoreBoardInfo.at(i).inventory.item.setAbsolutePosition(m_scoreBoardInfo.at(i).inventory.background.left, m_scoreBoardInfo.at(i).inventory.background.right, m_scoreBoardInfo.at(i).inventory.background.top + this->m_padding, m_scoreBoardInfo.at(i).inventory.background.bottom - this->m_padding);
			}

			// Player
			if (m_scoreBoardInfo.at(i).entryIndex == m_playerIndex)
			{
				float bottom = this->m_gridPosition.getAbsolutePosition().m_bottom - this->m_BlockHeight * enemy;

				m_scoreBoardInfo.at(i).colorItem = this->calculatePosition(left, bottom, width, height);

				m_scoreBoardInfo.at(i).name.item.setAbsolutePosition(m_scoreBoardInfo.at(i).name.background.left, m_scoreBoardInfo.at(i).name.background.right, m_scoreBoardInfo.at(i).name.background.top + this->m_padding, m_scoreBoardInfo.at(i).name.background.bottom - this->m_padding);
				m_scoreBoardInfo.at(i).deposit.item.setAbsolutePosition(m_scoreBoardInfo.at(i).deposit.background.left, m_scoreBoardInfo.at(i).deposit.background.right, m_scoreBoardInfo.at(i).deposit.background.top + this->m_padding, m_scoreBoardInfo.at(i).deposit.background.bottom - this->m_padding);
				m_scoreBoardInfo.at(i).inventory.item.setAbsolutePosition(m_scoreBoardInfo.at(i).inventory.background.left, m_scoreBoardInfo.at(i).inventory.background.right, m_scoreBoardInfo.at(i).inventory.background.top + this->m_padding, m_scoreBoardInfo.at(i).inventory.background.bottom - this->m_padding);

				m_pickUpText.setAbsolutePosition(m_scoreBoardInfo.at(i).inventory.background.left, m_scoreBoardInfo.at(i).inventory.background.right + 130.0f, m_scoreBoardInfo.at(i).inventory.background.top + this->m_padding, m_scoreBoardInfo.at(i).inventory.background.bottom - this->m_padding);
			}
		}
	}
}

void PlayerInformation::updateSVG()
{
	if (m_scoreBoardInfo.size() > 0)
	{
		float x = m_scoreBoardInfo.at(m_playerIndex).colorItem.left;
		float y = m_scoreBoardInfo.at(m_playerIndex).colorItem.top + this->m_BlockHeight * 0.5f;
		this->m_playerIcon.setAbsolutePosition(x, y);

		x = m_scoreBoardInfo.at(0).colorItem.left;
		y = m_scoreBoardInfo.at(0).colorItem.top + this->m_BlockHeight * 0.5f;
		this->m_enemyIcon.setAbsolutePosition(x, y);

		float width = this->m_gridPosition.getAbsolutePosition().m_width * 0.25f;
		x = m_scoreBoardInfo.at(0).deposit.background.left + width * 0.5f;
		y = m_scoreBoardInfo.at(0).deposit.background.top - this->m_iconSize * 0.4f;
		this->m_depositIcon.setAbsolutePosition(x, y);

		x = m_scoreBoardInfo.at(0).inventory.background.left + width * 0.5f;
		y = m_scoreBoardInfo.at(0).inventory.background.top - this->m_iconSize * 0.4f;
		this->m_inventoryIcon.setAbsolutePosition(x, y);

		x = m_scoreBoardInfo.at(0).ping.background.left + width * 0.5f;
		y = m_scoreBoardInfo.at(0).ping.background.top - this->m_iconSize * 0.4f;
		this->m_pingIcon.setAbsolutePosition(x, y);

		// Set position of waving flag for all players
		for (int i = 0; i < m_scoreBoardInfo.size(); i++)
		{
			x = m_scoreBoardInfo.at(i).inventory.background.right + width * 0.4f;
			y = m_scoreBoardInfo.at(i).inventory.background.bottom - this->m_iconSize * 0.4f;

			// Move flag to make room for ping column
			if (Controls::controlDown(Controls::SCOREBOARD))
				x += width * 1.1f;

			m_scoreBoardInfo.at(i).victoryIcon.setAbsolutePosition(x, y);
		}
	}
}

D2D1_RECT_F PlayerInformation::calculatePosition(float left, float bottom, float width, float height)
{
	return D2D1::RectF(left, (bottom - height), (left + width), bottom);
}

void PlayerInformation::scale()
{
	// Will be done at a later stage
}

void PlayerInformation::update()
{
	this->updateBackground();
	this->updateBars();
	this->updateTextAndColor();
	this->updateSVG();
}

void PlayerInformation::draw(const D2D1::Matrix3x2F& transform)
{
	this->drawBackground(transform);
	this->drawBars(transform);
	this->drawTextAndColor(transform);
	this->drawSVG(transform);
}

void PlayerInformation::drawBackground(const D2D1::Matrix3x2F& transform)
{
	if (Controls::controlDown(Controls::SCOREBOARD) || m_scoreBoardInfo.size() <= 3)
	{
		// Show full leaderboard
		for (int i = 0; i < m_scoreBoardInfo.size(); i++)
		{
			this->setBrush(m_backgroundColor.m_color, m_backgroundColor.m_opacity);
			Graphics2D::FillRectangle(m_scoreBoardInfo.at(i).name.background, m_brush.Get());
			Graphics2D::FillRectangle(m_scoreBoardInfo.at(i).inventory.background, m_brush.Get());
			Graphics2D::FillRectangle(m_scoreBoardInfo.at(i).deposit.background, m_brush.Get());

			if (Controls::controlDown(Controls::SCOREBOARD) && !Network::getInstance()->getLobbySettings().teams)
				Graphics2D::FillRectangle(m_scoreBoardInfo.at(i).ping.background, m_brush.Get());

			this->setBrush(m_scoreBoardInfo.at(i).color.m_color, 0.25f);
			Graphics2D::FillRectangle(m_scoreBoardInfo.at(i).name.background, m_brush.Get());
			Graphics2D::FillRectangle(m_scoreBoardInfo.at(i).inventory.background, m_brush.Get());
			Graphics2D::FillRectangle(m_scoreBoardInfo.at(i).deposit.background, m_brush.Get());

			if (Controls::controlDown(Controls::SCOREBOARD) && !Network::getInstance()->getLobbySettings().teams)
				Graphics2D::FillRectangle(m_scoreBoardInfo.at(i).ping.background, m_brush.Get());
		}
	}
	else
	{
		// Show yourself and one other person
		for (int i = 0; i < m_scoreBoardInfo.size(); i++)
		{
			int enemy = 0;
			if (m_playerIndex == 0 && m_scoreBoardInfo.size() > 1)
				enemy = 1;

			if (m_scoreBoardInfo.at(i).entryIndex == m_playerIndex || m_scoreBoardInfo.at(i).entryIndex == enemy)
			{
				this->setBrush(m_backgroundColor.m_color, m_backgroundColor.m_opacity);
				Graphics2D::FillRectangle(m_scoreBoardInfo.at(i).name.background, m_brush.Get());
				Graphics2D::FillRectangle(m_scoreBoardInfo.at(i).inventory.background, m_brush.Get());
				Graphics2D::FillRectangle(m_scoreBoardInfo.at(i).deposit.background, m_brush.Get());

				this->setBrush(m_scoreBoardInfo.at(i).color.m_color, 0.25f);
				Graphics2D::FillRectangle(m_scoreBoardInfo.at(i).name.background, m_brush.Get());
				Graphics2D::FillRectangle(m_scoreBoardInfo.at(i).inventory.background, m_brush.Get());
				Graphics2D::FillRectangle(m_scoreBoardInfo.at(i).deposit.background, m_brush.Get());
			}
		}
	}
}

void PlayerInformation::drawBars(const D2D1::Matrix3x2F& transform)
{
	if (Controls::controlDown(Controls::SCOREBOARD) || m_scoreBoardInfo.size() <= 3)
	{
		// Show full leaderboard
		for (int i = 0; i < m_scoreBoardInfo.size(); i++)
		{
			this->setBrush(m_scoreBoardInfo.at(i).color.m_color, m_scoreBoardInfo.at(i).color.m_opacity);
			Graphics2D::FillRectangle(m_scoreBoardInfo.at(i).name.bottomBar, m_brush.Get());
			Graphics2D::FillRectangle(m_scoreBoardInfo.at(i).inventory.bottomBar, m_brush.Get());
			Graphics2D::FillRectangle(m_scoreBoardInfo.at(i).deposit.bottomBar, m_brush.Get());

			if (Controls::controlDown(Controls::SCOREBOARD) && !Network::getInstance()->getLobbySettings().teams)
				Graphics2D::FillRectangle(m_scoreBoardInfo.at(i).ping.bottomBar, m_brush.Get());

			this->setBrush(m_scoreBoardInfo.at(i).color.m_color, m_scoreBoardInfo.at(i).color.m_opacity);
			Graphics2D::FillRectangle(m_scoreBoardInfo.at(i).name.topBar, m_brush.Get());
			Graphics2D::FillRectangle(m_scoreBoardInfo.at(i).inventory.topBar, m_brush.Get());
			Graphics2D::FillRectangle(m_scoreBoardInfo.at(i).deposit.topBar, m_brush.Get());

			if (Controls::controlDown(Controls::SCOREBOARD) && !Network::getInstance()->getLobbySettings().teams)
				Graphics2D::FillRectangle(m_scoreBoardInfo.at(i).ping.topBar, m_brush.Get());
		}
	}
	else
	{
		// Show yourself and one other person
		for (int i = 0; i < m_scoreBoardInfo.size(); i++)
		{
			int enemy = 0;
			if (m_playerIndex == 0 && m_scoreBoardInfo.size() > 1)
				enemy = 1;

			if (m_scoreBoardInfo.at(i).entryIndex == m_playerIndex || m_scoreBoardInfo.at(i).entryIndex == enemy)
			{
				this->setBrush(m_scoreBoardInfo.at(i).color.m_color, m_scoreBoardInfo.at(i).color.m_opacity);
				Graphics2D::FillRectangle(m_scoreBoardInfo.at(i).name.bottomBar, m_brush.Get());
				Graphics2D::FillRectangle(m_scoreBoardInfo.at(i).inventory.bottomBar, m_brush.Get());
				Graphics2D::FillRectangle(m_scoreBoardInfo.at(i).deposit.bottomBar, m_brush.Get());

				this->setBrush(m_scoreBoardInfo.at(i).color.m_color, m_scoreBoardInfo.at(i).color.m_opacity);
				Graphics2D::FillRectangle(m_scoreBoardInfo.at(i).name.topBar, m_brush.Get());
				Graphics2D::FillRectangle(m_scoreBoardInfo.at(i).inventory.topBar, m_brush.Get());
				Graphics2D::FillRectangle(m_scoreBoardInfo.at(i).deposit.topBar, m_brush.Get());
			}
		}
	}
}

void PlayerInformation::drawTextAndColor(const D2D1::Matrix3x2F& transform)
{
	if (Controls::controlDown(Controls::SCOREBOARD) || m_scoreBoardInfo.size() <= 3)
	{
		// Show full leaderboard
		for (int i = 0; i < m_scoreBoardInfo.size(); i++)
		{
			this->setBrush(m_scoreBoardInfo.at(i).color.m_color, m_scoreBoardInfo.at(i).color.m_opacity);

			m_scoreBoardInfo.at(i).name.item.render(transform);
			m_scoreBoardInfo.at(i).inventory.item.render(transform);
			m_scoreBoardInfo.at(i).deposit.item.render(transform);

			if (Controls::controlDown(Controls::SCOREBOARD) && !Network::getInstance()->getLobbySettings().teams)
				m_scoreBoardInfo.at(i).ping.item.render(transform);
		}
	}
	else
	{
		// Show yourself and one other person
		for (int i = 0; i < m_scoreBoardInfo.size(); i++)
		{
			int enemy = 0;
			if (m_playerIndex == 0 && m_scoreBoardInfo.size() > 1)
				enemy = 1;

			if (m_scoreBoardInfo.at(i).entryIndex == m_playerIndex || m_scoreBoardInfo.at(i).entryIndex == enemy)
			{
				this->setBrush(m_scoreBoardInfo.at(i).color.m_color, m_scoreBoardInfo.at(i).color.m_opacity);

				m_scoreBoardInfo.at(i).name.item.render(transform);
				m_scoreBoardInfo.at(i).inventory.item.render(transform);
				m_scoreBoardInfo.at(i).deposit.item.render(transform);
			}
		}
	}

	// Show pickup text when appropriate (timer + not showing ping + not showing flag)
	if (m_playerIndex < m_scoreBoardInfo.size()
		&& m_pickUpTimer > 0.0f
		&& !Controls::controlDown(Controls::SCOREBOARD)
		&& !(std::stoi(m_scoreBoardInfo.at(m_playerIndex).deposit.item.getText()) + std::stoi(m_scoreBoardInfo.at(m_playerIndex).inventory.item.getText()) >= Network::getInstance()->getLobbySettings().pointsGoal))
		m_pickUpText.render(transform);
}

void PlayerInformation::drawSVG(const D2D1::Matrix3x2F& transform)
{
	this->m_playerIcon.render(transform);
	this->m_inventoryIcon.render(transform);
	this->m_depositIcon.render(transform);

	// If you are leading, don't show crown
	if (m_playerIndex != 0)
		this->m_enemyIcon.render(transform);

	if (Controls::controlDown(Controls::SCOREBOARD) && !Network::getInstance()->getLobbySettings().teams)
		this->m_pingIcon.render(transform);

	// Show flags next to players with enough minerals to win
	for (int i = 0; i < m_scoreBoardInfo.size(); i++)
	{
		// If number of minerals is enough...
		if (std::stoi(m_scoreBoardInfo.at(i).deposit.item.getText()) + std::stoi(m_scoreBoardInfo.at(i).inventory.item.getText()) >= Network::getInstance()->getLobbySettings().pointsGoal)
		{
			int enemy = 0;
			if (m_playerIndex == 0 && m_scoreBoardInfo.size() > 1)
				enemy = 1;

			// and we're showing the entry for that player, then render flag.
			if (Controls::controlDown(Controls::SCOREBOARD) || m_scoreBoardInfo.size() <= 3 || m_scoreBoardInfo.at(i).entryIndex == m_playerIndex || m_scoreBoardInfo.at(i).entryIndex == enemy)
				m_scoreBoardInfo.at(i).victoryIcon.render();
		}
	}
}

//void PlayerInformation::setSubWidgets(D2D1::Matrix3x2F matrix, MATRIX_TYPE type)
//{
//	switch (type)
//	{
//	case UIComponent::MATRIX_TYPE::ROTATION:
//		this->m_playerIcon.setRotation(matrix);
//		this->m_enemyIcon.setRotation(matrix);
//		this->m_inventoryIcon.setRotation(matrix);
//		this->m_depositIcon.setRotation(matrix);
//		this->m_pingIcon.setRotation(matrix);
//		for (int i = 0; i < m_scoreBoardInfo.size(); i++)
//			m_scoreBoardInfo.at(i).victoryIcon.setRotation(matrix);
//		break;
//	case UIComponent::MATRIX_TYPE::SCALE:
//		this->m_playerIcon.setScale(matrix);
//		this->m_enemyIcon.setScale(matrix);
//		this->m_inventoryIcon.setScale(matrix);
//		this->m_depositIcon.setScale(matrix);
//		this->m_pingIcon.setScale(matrix);
//		for (int i = 0; i < m_scoreBoardInfo.size(); i++)
//			m_scoreBoardInfo.at(i).victoryIcon.setScale(matrix);
//		break;
//	case UIComponent::MATRIX_TYPE::TRANSLATION:
//		// We kinda need a special case for translation where we add the previous values togehter with the new ones
//		this->m_playerIcon.setTranslation(matrix);
//		this->m_enemyIcon.setTranslation(matrix);
//		this->m_inventoryIcon.setTranslation(matrix);
//		this->m_depositIcon.setTranslation(matrix);
//		this->m_pingIcon.setTranslation(matrix);
//		for (int i = 0; i < m_scoreBoardInfo.size(); i++)
//			m_scoreBoardInfo.at(i).victoryIcon.setTranslation(matrix);
//		break;
//	case UIComponent::MATRIX_TYPE::SKEW:
//		this->m_playerIcon.setSkew(matrix);
//		this->m_enemyIcon.setSkew(matrix);
//		this->m_inventoryIcon.setSkew(matrix);
//		this->m_depositIcon.setSkew(matrix);
//		this->m_pingIcon.setSkew(matrix);
//		for (int i = 0; i < m_scoreBoardInfo.size(); i++)
//			m_scoreBoardInfo.at(i).victoryIcon.setSkew(matrix);
//		break;
//	default:
//		break;
//	}
//}

PlayerInformation::PlayerInformation(GridPosition position) noexcept
{
	this->m_gridPosition = position;

	this->m_backgroundColor.m_color = 0x2e222f;
	this->m_backgroundColor.m_opacity = 0.5f;

	this->m_barColor.m_color = 0xffffff;
	this->m_barColor.m_opacity = 1.0f;

	std::shared_ptr<TextFormat> textFormat = std::make_shared<TextFormat>(L"Blogger Sans", 30.0f);
	m_pickUpText.setFormat(textFormat);
	m_pickUpText.setText(L"");

	//We still need to create the icons first to load in the correct file
	m_playerIcon = SVGLoader(GridPosition(0.0f, 0.f, this->m_iconSize * 0.7f, this->m_iconSize * 0.7f), L"informationArrow.svg");
	m_enemyIcon = SVGLoader(GridPosition(0.0f, 0.f, this->m_iconSize * 0.7f, this->m_iconSize * 0.7f), L"crown.svg");
	m_inventoryIcon = SVGLoader(GridPosition(0.0f, 0.f, this->m_iconSize, this->m_iconSize), L"inventory.svg");
	m_depositIcon = SVGLoader(GridPosition(0.0f, 0.f, this->m_iconSize, this->m_iconSize), L"depositIcon.svg");
	m_pingIcon = SVGLoader(GridPosition(0.0f, 0.f, this->m_iconSize * 0.7f, this->m_iconSize * 0.7f), L"ping.svg");

	this->updateBackground();
	this->updateBars();
	this->updateTextAndColor();
	this->updateSVG();
}

void PlayerInformation::updateInformation(ClientID id, int entryIndex, std::wstring name, std::wstring inventoryAmount, std::wstring depositAmount, UINT32 color, int ping)
{
	for (int i = 0; i < m_scoreBoardInfo.size(); i++)
	{
		if (m_scoreBoardInfo.at(i).entryIndex == entryIndex)
		{
			m_scoreBoardInfo.at(i).name.item.setText(name);
			m_scoreBoardInfo.at(i).inventory.item.setText(inventoryAmount);
			m_scoreBoardInfo.at(i).deposit.item.setText(depositAmount);
			m_scoreBoardInfo.at(i).color.m_color = color;
			m_scoreBoardInfo.at(i).ping.item.setText(std::to_wstring(ping) + L" ms");

			// Update which entry the player is
			if (id == Network::getInstance()->getClientId())
				m_playerIndex = i;
		}
	}
}

void PlayerInformation::createNewEntry(ClientID id, int entryIndex, std::wstring name, std::wstring inventoryAmount, std::wstring depositAmount, UINT32 color, int ping)
{
	std::shared_ptr<TextFormat> textFormat = std::make_shared<TextFormat>(L"Blogger Sans", 24.0f);
	std::shared_ptr<TextFormat> pingFormat = std::make_shared<TextFormat>(L"Blogger Sans", 20.0f);
	pingFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

	row newEntry;
	newEntry.id = id;
	newEntry.entryIndex = entryIndex;

	newEntry.name.item.setText(name);
	newEntry.inventory.item.setText(inventoryAmount);
	newEntry.deposit.item.setText(depositAmount);
	newEntry.ping.item.setText(std::to_wstring(ping) + L" ms");

	newEntry.name.item.setFormat(textFormat);
	newEntry.inventory.item.setFormat(textFormat);
	newEntry.deposit.item.setFormat(textFormat);
	newEntry.ping.item.setFormat(pingFormat);

	newEntry.color.m_color = color;
	newEntry.victoryIcon = SVGLoader(GridPosition(0.0f, 0.f, this->m_iconSize * 0.6f, this->m_iconSize * 0.7f), L"flag.svg");

	m_scoreBoardInfo.push_back(newEntry);

	this->updateBackground();
	this->updateBars();
	this->updateTextAndColor();
	this->updateSVG();
}

void PlayerInformation::clearEntries()
{
	m_scoreBoardInfo.clear();
	m_playerIndex = 0;
}

void PlayerInformation::inventoryChange(int change, float timer)
{
	if (m_pickUpTimer > 0.f && m_pickUpChange > 0 && change > 0)
		m_pickUpChange += change; // positive change
	else if (m_pickUpTimer > 0.f && m_pickUpChange < 0 && change < 0)
		m_pickUpChange += change; // negative change
	else {
		m_pickUpChange = change; // set change
	}
	
	m_pickUpTimer = timer;
	m_pickUpTimer2 = 0.0f;
	m_pickUpText.setOpacity(1.0f);

	if (m_pickUpChange < 0)
		m_pickUpText.setText(std::to_wstring(m_pickUpChange));
	else if (m_pickUpChange == 0)
		m_pickUpText.setText(L"-" + std::to_wstring(m_pickUpChange));
	else
		m_pickUpText.setText(L"+" + std::to_wstring(m_pickUpChange));

	// Keep a local inventory for sandbox purposes
	if (Network::getInstance()->m_gameState == ClientGameState::offline)
	{
		m_localInventory += change;
		if (m_scoreBoardInfo.size() > 0)
			m_scoreBoardInfo.at(0).inventory.item.setText(std::to_wstring(m_localInventory));
	}
}

void PlayerInformation::update(double dt)
{
	// Update fade of pickup text
	if (m_pickUpTimer >= 0.0f)
	{
		m_pickUpTimer -= float(dt);
		m_pickUpTimer2 += float(dt);

		if (m_pickUpTimer < 0.4f)
			m_pickUpText.setOpacity(m_pickUpTimer * 2.0f);
		else if (m_pickUpTimer2 < 0.2f)
			m_pickUpText.setOpacity(1.0f - m_pickUpTimer2);
	}

	this->updateBackground();
	this->updateBars();
	this->updateTextAndColor();
	this->updateSVG();

	// Update flag animation
	m_animationTimer += float(dt * 7.0);
	for (int i = 0; i < m_scoreBoardInfo.size(); i++)
	{
		// Flip image
		//D2D1::Matrix3x2F scaleMat = D2D1::Matrix3x2F::Scale(D2D1::SizeF(-1.0f, 1.0f), D2D1::Point2F(
		//	m_scoreBoardInfo.at(i).victoryIcon.getAbsolutePositon().m_left + m_scoreBoardInfo.at(i).victoryIcon.getAbsolutePositon().m_width * 0.5f,
		//	m_scoreBoardInfo.at(i).victoryIcon.getAbsolutePositon().m_bottom - m_scoreBoardInfo.at(i).victoryIcon.getAbsolutePositon().m_height * 0.5f));
		//m_scoreBoardInfo.at(i).victoryIcon.setScale(scaleMat);
		m_scoreBoardInfo.at(i).victoryIcon.setScale(float2(-1, 1));

		// Rotate image
		//D2D1::Matrix3x2F rotMat;
		//D2D1MakeRotateMatrix(12.0f * sin(m_animationTimer), D2D1::Point2F(
		//	m_scoreBoardInfo.at(i).victoryIcon.getAbsolutePositon().m_left + m_scoreBoardInfo.at(i).victoryIcon.getAbsolutePositon().m_width * 0.9f,
		//	m_scoreBoardInfo.at(i).victoryIcon.getAbsolutePositon().m_bottom - m_scoreBoardInfo.at(i).victoryIcon.getAbsolutePositon().m_height * 0.5f),
		//	&rotMat);
		//m_scoreBoardInfo.at(i).victoryIcon.setRotation(rotMat);
		m_scoreBoardInfo.at(i).victoryIcon.setRotation(12.0f * sin(m_animationTimer));
	}
}

int PlayerInformation::getSize() const
{
	return (int)m_scoreBoardInfo.size();;
}
