#pragma once
#include "ToolTypes.h"

namespace LeaderboardCollectionTimeTrial {
	const std::string Identifier = "Mineral Collection Time Trial"; // name of leaderboard in steamworks
	static std::vector<int32> ToScoreDetails(MeleeToolType meleeTool, ExplosionToolType explosionTool, MovementToolType movementTool, ScannerToolType scannerTool) {
		std::vector<int32> data;
		int32 loadoutData =
			((int32)meleeTool << (8 * 0)) +
			((int32)explosionTool << (8 * 1)) +
			((int32)movementTool << (8 * 2)) +
			((int32)scannerTool << (8 * 3));
		data.push_back(loadoutData);
		return data;
	}
	static bool FromScoreDetails(const std::vector<int32>& scoreDetails, MeleeToolType& meleeTool, ExplosionToolType& explosionTool, MovementToolType& movementTool, ScannerToolType& scannerTool) {
		if (scoreDetails.size() == 1) {
			int32 loadoutData = scoreDetails[0];
			meleeTool = MeleeToolType((loadoutData >> (8 * 0)) & 0xFF);
			explosionTool = ExplosionToolType((loadoutData >> (8 * 1)) & 0xFF);
			movementTool = MovementToolType((loadoutData >> (8 * 2)) & 0xFF);
			scannerTool = ScannerToolType((loadoutData >> (8 * 3)) & 0xFF);
			return true;
		}
		return false; // invalid data
	}
}