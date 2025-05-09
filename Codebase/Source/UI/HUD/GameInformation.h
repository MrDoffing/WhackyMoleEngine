#pragma once

class PlayerInfo : public UIComponent {
private:
	struct block
	{
		std::shared_ptr<TextFormat> format;
		std::shared_ptr<UIRectangle> background;
		std::shared_ptr<Text> text;
	};
	
	ClientID m_id;
	block m_position;
	block m_player;
	block m_bag;
	block m_deposit;
	block m_ping;


public:
	PlayerInfo(GridPosition position = GridPosition()) noexcept;
	virtual ~PlayerInfo() = default;

	const int getLeaderboardPosition();
	void updateID(ClientID id);
	void updatePosition(int position);
	void updateName(std::wstring name);
	void updateBag(int bag);
	void updateDeposit(int deposit);
	void updatePlayerColor(UINT32 color);
	void updatePing(int ping);
};

class GameInformation : public UIComponent
{
private:
	std::vector<PlayerInfo> m_leaderboard;

	void scale() override;
	void update() override;
	void draw(const D2D1::Matrix3x2F& transform) override;
public:
	GameInformation(GridPosition position) noexcept;
	virtual ~GameInformation() = default;


	void updateLeaderboard(ClientID id, int leaderboardPosition, std::wstring name, int bag, int deposit, UINT32 color, int ping);
	void createPlayerEntry(ClientID id, int leaderboardPosition, std::wstring name, int bag, int deposit, UINT32 color, int ping);
	void clearEntries();


	void bagChange(int change, float timer);
	void update(double dt);
	int getSize() const;
};

/*
TODO:
1. add players to leaderboard
need name, color and ID to create them, rest is 0

*/