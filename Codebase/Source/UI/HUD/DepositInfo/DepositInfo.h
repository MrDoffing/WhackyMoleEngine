#pragma once
#include "_UIWidgets.h"

class DepositInfo : public UIComponent
{
private:
	struct StationInfo : public UIComponent {
		std::shared_ptr<Text> inventoryText;
		std::shared_ptr<SVGLoader> stationIcon;
		double inactiveTimer = 0.0;
		
		void draw(const D2D1::Matrix3x2F& transform) override
		{
			inventoryText->render(transform);
			stationIcon->render(transform);
		}
	};
	std::map<int, StationInfo> m_stationIcons;

	int m_nrOfStations = 0;

	void checkStationId(int id);

	void draw(const D2D1::Matrix3x2F& transform) override;

public:
	DepositInfo();
	~DepositInfo();

	void update(double dt);

	void onEvent(const Event* e) override;
};