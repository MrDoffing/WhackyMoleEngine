#pragma once

class PlayerInfo : public UIComponent {
private:
	struct block
	{
		std::shared_ptr<UIRectangle> background;
		std::shared_ptr<Text> text;
	};
	
	//smoother layout and movement of UI
	std::shared_ptr<UIGroup> m_UIRoot;

	//Base components of the leaderboard
	ClientID m_id;
	block m_position;
	block m_player;
	block m_bag;
	block m_deposit;
	block m_ping;

	//sizes and margins for editing
	const float m_scoreboardPadding = 15.0f;
	const float2 m_backgroundSize = float2(492.0f, 84.0f); //(W, H)		//DONE
	const float2 m_nameTextBoxSize = float2(415.0f, 68.0f); //(W ,H )
	const float m_backgroundRoundness = 9.0f; //DONE

	const float m_outlineSize = 10.0f; //DONE
	const float m_screenPaddingLeft = 22.0f; //DONE
	const float m_screenPaddingBottom = 31.0f; //DONE

	const float m_ItemBoxPadding = 12.0f; //between bag, deposit and background outline
	const float m_ItemBoxPaddingInternal = 12.0f; //between the bag and deposit box & Name and position
	const float2 m_itemBackgroundSize = float2(65.0f, 60.0f); //(W, H) //DONE

	const float m_item_roundness = 5.0f; //DONE
	const float m_positionBoxPadding = 8.0f; //between position background and background outline
	const float2 m_positionBackgroundSize = float2(52.0f, 68.0f); //(W, H) //DONE

	const float m_positionFontSize = 72.0f; //DONE
	const float m_playerFontSize = 36.0f;
	const float m_itemFontSize = 48.0f; //DONE
	const float m_pingFontSize = 24.0f;

	void draw(const D2D1::Matrix3x2F& transform) override;
public:
	PlayerInfo() noexcept;
	virtual ~PlayerInfo() = default;

	const int getLeaderboardPosition();
	void updateID(ClientID id);
	void updatePosition(int position);
	void updateName(std::wstring name);
	void updateBag(int bag);
	void updateDeposit(int deposit);
	void updatePlayerColor(UINT32 color);
	void updatePing(int ping);

	void updateScoreboard(int i, int nrOfPlayers);
	const float2 getBackgroundSize();
	const float2 getItemSize();
	const float getScreenPaddingLeft();
	const float getScreenPaddingBottom();
	const float getItemPaddingInternal();
	const float getItemPadding();
	const float getScoreboardPadding();
};

class GameInformation : public UIComponent
{
private:
	const float m_iconPadding = 9.0f;
	const float2 m_iconSize = float2(92.3f, 67.2f);
	SVGLoader m_bagIcon;
	SVGLoader m_depositIcon;

	std::vector<PlayerInfo> m_leaderboard;
	PlayerInfo m_localPlayer;

	//const float m_padding = 36.6f; //padding between the leaderboard boxes

	//std::shared_ptr<TextFormat> m_playerAnditemformat;
	//std::shared_ptr<TextFormat> m_positionformat;
	//const float m_positionFontSize = 72.0f;
	//const float m_itemFontSize = 48.0f;

	void draw(const D2D1::Matrix3x2F& transform) override;
public:
	GameInformation() noexcept;
	virtual ~GameInformation() = default;


	void updateLeaderboard(ClientID id, int leaderboardPosition, std::wstring name, int bag, int deposit, UINT32 color, int ping);
	void createPlayerEntry(ClientID id, int leaderboardPosition, std::wstring name, int bag, int deposit, UINT32 color, int ping);
	void clearEntries();


	void bagChange(int change, float timer);
	void update() override;
	int getSize() const;
};