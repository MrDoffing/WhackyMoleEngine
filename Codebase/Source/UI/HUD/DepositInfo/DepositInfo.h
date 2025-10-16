#pragma once
#include "_UIWidgets.h"

class DepositInfo : public UIComponent
{
private:
	struct StationInfo : public UIComponent {
		std::shared_ptr<UIRectangle> background;
		std::shared_ptr<Text> countdownText;
		std::shared_ptr<Text> inventoryText;
		std::shared_ptr<SVGLoader> stationIcon;
		double inactiveTimer = 0.0;
		
		void draw(const D2D1::Matrix3x2F& transform) override
		{
			background->render(transform);
			stationIcon->render(transform);
			inventoryText->render(transform);
			countdownText->render(transform);
		}
	};

	std::wstring m_DepositFull = L"DepositStation_Full.svg";
	std::wstring m_DepositNormal = L"DepositStation_Normal.svg";
	std::wstring m_DepositEmpty = L"DepositStation_Empty.svg";
	std::map<int, StationInfo> m_stationIcons;

	int m_nrOfStations = 0;

	void checkStationId(int id);

	void draw(const D2D1::Matrix3x2F& transform) override;
	void refreshUI() override;
public:
	DepositInfo();
	~DepositInfo();

	void update(float dt);

	void onEvent(const Event* e) override;
};