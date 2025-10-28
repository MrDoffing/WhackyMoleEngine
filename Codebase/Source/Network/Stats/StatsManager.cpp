#include "pch.h"
#include "StatsManager.h"

std::string StatsManager::getApiName(Achievement achievement) const
{
	switch (achievement)
	{
	case StatsManager::Achievement::start_game:
		return "start_game";
	case StatsManager::Achievement::kills_1000:
		return "kills_1000";
	case StatsManager::Achievement::first_mineral:
		return "first_mineral";
	default:
		return "";
	}
}

std::string StatsManager::getApiName(UserStat stat) const
{
	switch (stat)
	{
	case StatsManager::UserStat::kills:
		return "kills";
	case StatsManager::UserStat::minerals:
		return "minerals";
	default:
		return "";
	}
}

void StatsManager::requestCurrentStats()
{
	m_ioStats.requestCurrentStats();
}

void StatsManager::earnAchievement(Achievement achievement)
{
	if (!m_ioStats.isUserStatsReceived())
		return;

	m_ioStats.setAchievement(getApiName(achievement));
	m_updatedUserStats = true;
}

void StatsManager::userStat_earnKill()
{
	if (!m_ioStats.isUserStatsReceived())
		return;

	const std::string apiName = getApiName(UserStat::kills);
	int32 userStatKills = 0;
	if (m_ioStats.getStat(apiName, userStatKills)) {
		userStatKills += 1;
		m_ioStats.setStat(apiName, userStatKills);
		m_updatedUserStats = true;
	}
}

void StatsManager::userStat_collectedMinerals(int count)
{
	if (!m_ioStats.isUserStatsReceived())
		return;

	const std::string apiName = getApiName(UserStat::minerals);
	int32 userStatCollectedMinerals = 0;
	if (m_ioStats.getStat(apiName, userStatCollectedMinerals)) {
		userStatCollectedMinerals += count;
		m_ioStats.setStat(apiName, userStatCollectedMinerals);
		m_updatedUserStats = true;
	}
}

void StatsManager::update(float dt)
{
	// handle store stats
	if (m_updatedUserStats) {
		m_storeStatsTimer += dt;
		if (m_storeStatsTimer >= m_storeStatsCycleDuration) {
			m_storeStatsTimer = 0.f;
			m_ioStats.storeStats();
			m_updatedUserStats = false;
		}
	}
	else {
		m_storeStatsTimer = 0.f; // reset
	}
}

void StatsManager::imguiProperties()
{
	if (ImGui::TreeNode("Stats Interface")) {
		m_ioStats.imguiProperties();
		ImGui::TreePop();
	}
	static std::array<std::string, (int)Achievement::LENGTH> achievementApiNames;
	if (achievementApiNames[0] == "") {
		for (size_t i = 0; i < achievementApiNames.size(); i++)
			achievementApiNames[i] = getApiName((Achievement)i);
	}
	static Achievement selectedAchievement;
	SimpleImGui::ComboSelector<Achievement>("Achievements", selectedAchievement, achievementApiNames);
	ImGui::SameLine();
	if (ImGui::Button("Earn Achievement")) {
		earnAchievement(selectedAchievement);
	}
}

StatsManager::StatsManager()
{
}
