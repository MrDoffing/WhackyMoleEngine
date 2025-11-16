#include "pch.h"
#include "StatsManager.h"

std::string StatsManager::getApiName(Achievement achievement) const
{
	return m_achievementsInfo[(int)achievement].apiName;
}

std::string StatsManager::getApiName(UserStat stat) const
{
	return m_userStatsInfo[(int)stat].apiName;
}

const StatsManager::AchievementInfo& StatsManager::getAchievementInfo(Achievement achievement) const
{
	return m_achievementsInfo[(int)achievement];
}

const StatsManager::UserStatInfo& StatsManager::getUserStatInfo(UserStat stat) const
{
	return m_userStatsInfo[(int)stat];
}

bool StatsManager::getUserStat(UserStat stat, float& value) const
{
	const UserStatInfo& info = getUserStatInfo(stat);
	if (info.dataType == UserStatDataType::Float) {
		return m_ioStats.getStat(info.apiName, value);
	}
	else if (info.dataType == UserStatDataType::Int) {
		int32 retVal;
		if (m_ioStats.getStat(info.apiName, retVal)) {
			value = (float)retVal;
			return true;
		}
		else {
			return false;
		}
	}
	return false;
}

void StatsManager::incrementStat(UserStat stat, int amount)
{
	if (!isInterfaceAvailable())
		return;

	const std::string apiName = getApiName(stat);
	int32 userStat = 0;
	if (m_ioStats.getStat(apiName, userStat)) {
		userStat += amount;
		m_ioStats.setStat(apiName, userStat);
		m_updatedUserStats = true;
	}
}

void StatsManager::incrementStat(UserStat stat, float amount)
{
	if (!isInterfaceAvailable())
		return;

	const std::string apiName = getApiName(stat);
	float userStat = 0;
	if (m_ioStats.getStat(apiName, userStat)) {
		userStat += amount;
		m_ioStats.setStat(apiName, userStat);
		m_updatedUserStats = true;
	}
}

void StatsManager::requestCurrentStats()
{
	m_ioStats.requestCurrentStats();
}

void StatsManager::uploadStats()
{
	m_ioStats.storeStats();
}

bool StatsManager::isInterfaceAvailable() const
{
	return m_ioStats.isUserStatsReceived();
}

bool StatsManager::getAchievement(Achievement achievement) const
{
	bool haveAchievement = false;

	if (isInterfaceAvailable()) {
		std::string apiName = getApiName(achievement);
		if (apiName != "<none>")
			haveAchievement = m_ioStats.getAchievement(apiName);
	}

	return haveAchievement;
}

float StatsManager::getAchievementProgress(Achievement achievement) const
{
	const AchievementInfo& info = getAchievementInfo(achievement);
	if (info.linkedToUserData) {
		float userStatValue = 0.f;
		if (getUserStat(info.userStat, userStatValue)) {
			return userStatValue / info.userStatMaxValue;
		}
	}
	ErrorLogger::log("Failed to fetch achievement progress!");
	return 0.f;
}

void StatsManager::earnAchievement(Achievement achievement)
{
	if (!isInterfaceAvailable())
		return;

	m_ioStats.setAchievement(getApiName(achievement));
	m_updatedUserStats = true;
}

void StatsManager::userStat_incrementKills(int kills)
{
	incrementStat(UserStat::kills, kills);
}

void StatsManager::userStat_incrementDeaths(int deaths)
{
	incrementStat(UserStat::deaths, deaths);
}

void StatsManager::userStat_incrementMineralsCollected(int count)
{
	incrementStat(UserStat::minerals_collected, count);
}

void StatsManager::userStat_incrementMineralsDeposited(int count)
{
	incrementStat(UserStat::minerals_deposited, count);
}

void StatsManager::userStat_incrementTerrainDestroyedMelee(float amount)
{
	incrementStat(UserStat::terrain_destroyed_melee, amount);
}

void StatsManager::userStat_incrementTerrainDestroyedBomb(float amount)
{
	incrementStat(UserStat::terrain_destroyed_bomb, amount);
}

void StatsManager::userStat_wonMatch()
{
	incrementStat(UserStat::matches_won, 1);
}

void StatsManager::userStat_lostMatch()
{
	incrementStat(UserStat::matches_lost, 1);
}

void StatsManager::userStat_incrementStolenMineralsUsingMagnet(int count)
{
	incrementStat(UserStat::minerals_stolen_magnet, count);
}

void StatsManager::userStat_incrementDestroyedMineralsUsingBombs(int count)
{
	incrementStat(UserStat::minerals_destroyed_bombs, count);
}

void StatsManager::userStat_incrementLongRangeKills(int count)
{
	incrementStat(UserStat::long_range_kills, count);
}

void StatsManager::update(float dt)
{
	// handle store stats
	if (AUTO_UPLOAD_STATS) {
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

	// handle start game achievement
	if (!m_earnedStartGameAchievement && isInterfaceAvailable()) {
		m_earnedStartGameAchievement = true;
		earnAchievement(Achievement::start_game);
		uploadStats(); // upload and give player notification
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
		uploadStats();
	}
	if (ImGui::TreeNode("User Stats")) {
		for (size_t i = 0; i < (size_t)UserStat::LENGTH; i++)
		{
			const std::string apiName = getApiName((UserStat)i);
			float value = 0;
			getUserStat((UserStat)i, value);
			ImGui::Text("%s: %f", apiName.c_str(), value);
		}
		ImGui::TreePop();
	}
}

StatsManager::StatsManager()
{
	// achievement info
	for (size_t i = 0; i < (int)Achievement::LENGTH; i++)
	{
		switch ((Achievement)i)
		{
		case Achievement::start_game:
			m_achievementsInfo[i] = { "start_game" };
			break;
		case Achievement::kills_1000:
			m_achievementsInfo[i] = {
				"kills_1000", // apiName
				UserStat::kills, // userStat apiName
				1000.f // userStat max value
			};
			break;
		case Achievement::minerals_collected_5000:
			m_achievementsInfo[i] = {
				"minerals_collected_5000", // apiName
				UserStat::minerals_collected, // userStat apiName
				5000.f // userStat max value
			};
			break;
		case Achievement::completed_tutorial:
			m_achievementsInfo[i] = { "completed_tutorial" };
			break;
		case Achievement::unlock_shovel:
			m_achievementsInfo[i] = {
				"unlock_shovel", // apiName
				UserStat::kills, // userStat apiName
				10.f // userStat max value
			};
			break;
		case Achievement::unlock_drill:
			m_achievementsInfo[i] = {
				"unlock_drill", // apiName
				UserStat::terrain_destroyed_melee, // userStat apiName
				20.f // userStat max value
			};
			break;
		case Achievement::unlock_rocket:
			m_achievementsInfo[i] = {
				"unlock_rocket", // apiName
				UserStat::long_range_kills, // userStat apiName
				3.f // userStat max value
			};
			break;
		case Achievement::unlock_magnetic_bomb:
			m_achievementsInfo[i] = {
				"unlock_magnetic_bomb", // apiName
				UserStat::minerals_stolen_magnet, // userStat apiName
				50.f // userStat max value
			};
			break;
		case Achievement::unlock_detonable_bomb:
			m_achievementsInfo[i] = {
				"unlock_detonable_bomb", // apiName
				UserStat::minerals_destroyed_bombs, // userStat apiName
				75.f // userStat max value
			};
			break;
		case Achievement::unlock_jetpack:
			m_achievementsInfo[i] = { "unlock_jetpack" };
			break;
		case Achievement::suicide:
			m_achievementsInfo[i] = { "suicide" };
			break;
		default:
			ErrorLogger::messageBox("Missing Achievement info for idx " + std::to_string(i));
				break;
		}
	}

	// user stat info
	for (size_t i = 0; i < (int)UserStat::LENGTH; i++)
	{
		switch ((UserStat)i)
		{
		case UserStat::kills:
			m_userStatsInfo[i] = { "kills", UserStatDataType::Int };
			break;
		case UserStat::deaths:
			m_userStatsInfo[i] = { "deaths", UserStatDataType::Int };
			break;
		case UserStat::minerals_collected:
			m_userStatsInfo[i] = { "minerals_collected", UserStatDataType::Int };
			break;
		case UserStat::minerals_deposited:
			m_userStatsInfo[i] = { "minerals_deposited", UserStatDataType::Int };
			break;
		case UserStat::terrain_destroyed_melee:
			m_userStatsInfo[i] = { "terrain_destroyed_melee", UserStatDataType::Float };
			break;
		case UserStat::terrain_destroyed_bomb:
			m_userStatsInfo[i] = { "terrain_destroyed_bomb", UserStatDataType::Float };
			break;
		case UserStat::matches_won:
			m_userStatsInfo[i] = { "matches_won", UserStatDataType::Int };
			break;
		case UserStat::matches_lost:
			m_userStatsInfo[i] = { "matches_lost", UserStatDataType::Int };
			break;
		case UserStat::minerals_stolen_magnet:
			m_userStatsInfo[i] = { "minerals_stolen_magnet", UserStatDataType::Int };
			break;
		case UserStat::minerals_destroyed_bombs:
			m_userStatsInfo[i] = { "minerals_destroyed_bombs", UserStatDataType::Int };
			break;
		case UserStat::long_range_kills:
			m_userStatsInfo[i] = { "long_range_kills", UserStatDataType::Int };
			break;
		default:
			ErrorLogger::messageBox("Missing UserStat info for idx " + std::to_string(i));
				break;
		}
	}
}
