#pragma once
#include "_UIWidgets.h"

class DepositInfo : public EventListener
{
private:
	struct StationInfo {
		std::shared_ptr<Text> inventoryText;
		std::shared_ptr<SVGLoader> stationIcon;
		double inactiveTimer = 0.0;
		
		void render()
		{
			inventoryText->render();
			stationIcon->render();
		}
	};
	std::map<int, StationInfo> m_stationIcons;

	int m_nrOfStations = 0;

	void checkStationId(int id);

public:
	DepositInfo();
	~DepositInfo();

	void update(double dt);
	void render();

	void onEvent(const Event* e) override;
};