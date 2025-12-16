#include "pch.h"
#include "IOSteamStats.h"

void IOSteamStats::OnUserStatsReceived(UserStatsReceived_t* pCallback)
{
	if (m_printSteamCallbacks)
		ErrorLogger::log("OnUserStatsReceived");
	const bool localUser = (pCallback->m_steamIDUser == SteamUser()->GetSteamID());
	if (localUser) {
		m_userStatsReceived = true;
	}
}

void IOSteamStats::OnUserStatsStored(UserStatsStored_t* pCallback)
{
	if (m_printSteamCallbacks)
		ErrorLogger::log("OnUserStatsStored");
}

void IOSteamStats::OnUserAchievementStored(UserAchievementStored_t* pCallback)
{
	if (m_printSteamCallbacks) {
		const std::string achievementName(pCallback->m_rgchAchievementName);
		const std::string progressString = (pCallback->m_nMaxProgress > 1) ?
			std::to_string(pCallback->m_nCurProgress) + "/" + std::to_string(pCallback->m_nMaxProgress) :
			"";
		ErrorLogger::log("OnUserAchievementStored - " + achievementName + " " + progressString);
	}
}

bool IOSteamStats::isInterfaceUnavailable() const
{
	return SteamUserStats() == nullptr;
}

void IOSteamStats::requestCurrentStats()
{
	if (isInterfaceUnavailable())
		return;

	/* Triggers callback
	* - OnUserStatsReceived
	*/
	if (!SteamUserStats()->RequestCurrentStats()) {
		ErrorLogger::logWarning("Failed calling SteamUserStats::RequestCurrentStats!");
	}
}

bool IOSteamStats::isUserStatsReceived() const
{
	return m_userStatsReceived;
}

void IOSteamStats::setStat(const std::string& apiName, int32 data)
{
	if (isInterfaceUnavailable())
		return;

	if (!SteamUserStats()->SetStat(apiName.c_str(), data)) {
		ErrorLogger::logWarning("Failed calling SteamUserStats::SetStat " + apiName);
	}
}

void IOSteamStats::setStat(const std::string& apiName, float data)
{
	if (isInterfaceUnavailable())
		return;

	if (!SteamUserStats()->SetStat(apiName.c_str(), data)) {
		ErrorLogger::logWarning("Failed calling SteamUserStats::SetStat " + apiName);
	}
}

bool IOSteamStats::getStat(const std::string& apiName, int32& value) const
{
	if (isInterfaceUnavailable())
		return false;

	if (!SteamUserStats()->GetStat(apiName.c_str(), &value)) {
		ErrorLogger::logWarning("Failed calling SteamUserStats::GetStat " + apiName);
		return false;
	}
	return true;
}

bool IOSteamStats::getStat(const std::string& apiName, float& value) const
{
	if (isInterfaceUnavailable())
		return false;

	if (!SteamUserStats()->GetStat(apiName.c_str(), &value)) {
		ErrorLogger::logWarning("Failed calling SteamUserStats::GetStat " + apiName);
		return false;
	}
	return true;
}

void IOSteamStats::storeStats()
{
	if (isInterfaceUnavailable())
		return;

	/* Triggers callback
	* - OnUserStatsStored
	* - OnUserAchievementStored
	*/
	if (!SteamUserStats()->StoreStats()) {
		ErrorLogger::logWarning("Failed calling SteamUserStats::StoreStats");
	}
}

void IOSteamStats::resetAllStats(bool achievementsToo)
{
#if DEV_MODE
	if (isInterfaceUnavailable())
		return;

	if (!SteamUserStats()->ResetAllStats(achievementsToo)) {
		ErrorLogger::logWarning("Failed calling SteamUserStats::ResetAllStats");
	}
#endif
}

void IOSteamStats::setAchievement(const std::string& apiName)
{
	if (isInterfaceUnavailable())
		return;

	if (!SteamUserStats()->SetAchievement(apiName.c_str())) {
		ErrorLogger::logWarning("Failed calling SteamUserStats::SetAchievement " + apiName);
	}
}

bool IOSteamStats::getAchievement(const std::string& apiName) const
{
	if (isInterfaceUnavailable())
		return false;

	bool achieved = false;
	if (!SteamUserStats()->GetAchievement(apiName.c_str(), &achieved)) {
		ErrorLogger::logWarning("Failed calling SteamUserStats::GetAchievement " + apiName);
		return false;
	}
	return achieved;
}

void IOSteamStats::imguiProperties()
{
	if (ImGui::Button("Store Stats")) {
		storeStats();
	}
	static bool resetAchievements = true;
	if (ImGui::Button("Reset All Stats")) {
		resetAllStats(resetAchievements);
	}
	ImGui::SameLine();
	ImGui::Checkbox("Include Achievements", &resetAchievements);

	ImGui::Separator();

	{ // set stat int
		static std::string statIntName;
		static int statIntValue = 0;
		ImGui::InputText("Name##1", &statIntName);
		ImGui::SameLine();
		ImGui::InputInt("Int Value", &statIntValue);
		if (ImGui::Button("Set Int Stat")) {
			setStat(statIntName, (int32)statIntValue);
		}
	}
	{ // set stat float
		static std::string statFloatName;
		static int statFloatValue = 0;
		ImGui::InputText("Name##2", &statFloatName);
		ImGui::SameLine();
		ImGui::InputInt("Float Value", &statFloatValue);
		if (ImGui::Button("Set Float Stat")) {
			setStat(statFloatName, (int32)statFloatValue);
		}
	}
	{ // set achievement
		static std::string achievementName;
		ImGui::InputText("Name##3", &achievementName);
		if (ImGui::Button("Set Achievement")) {
			setAchievement(achievementName);
		}
	}
}