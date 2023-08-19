#include "pch.h"
#include "Matchmaking.h"

namespace Matchmaking {


	void BucketItem::calcPriority()
	{
		priority = 0.f;
		int nrOfModes = 0;
		for (size_t i = 0; i < info.searchFlags.size(); i++)
			nrOfModes += info.searchFlags[i];
		priority -= nrOfModes * 10.f;
		priority += count * 10.f;
		priority += timeInQueue * 1.f;
	}

	BucketItem::BucketItem(const ClientItem& mmClient) :
		info(mmClient.info),
		type(BucketItemType::Client),
		//id(mmClient.client->getId()),
		id(mmClient.id),
		count(1),
		timeInQueue(mmClient.timeInQueue) {
		calcPriority();
	}

	BucketItem::BucketItem(const GroupItem& mmGroup) :
		info(mmGroup.info),
		type(BucketItemType::Group),
		//id(mmGroup.group->getId()),
		id(mmGroup.id),
		//count(mmGroup.group->getClients().size()),
		count(mmGroup.groupSize),
		timeInQueue(mmGroup.timeInQueue) {
		calcPriority();
	}

	bool Bucket::recursive_checkHits(int checkIdx, int openSlots, std::vector<int>& indexHits_out, const std::vector<int>& slotCapacity)
	{
		int cap = slotCapacity[checkIdx];
		if (openSlots > cap)
			return false; // index cannot fill open slots (precalculated) (optimization)
		int count = items[checkIdx].count;
		openSlots -= count;
		if (openSlots == 0) { // if item fits perfectly
			indexHits_out.push_back(checkIdx); // add self
			return true; // return successful hit search
		}
		else if (openSlots > 0) { // if open slots available
			for (size_t i = checkIdx + 1; i < items.size(); i++)
			{
				// check if item fits remaining slots
				if (recursive_checkHits((int)i, openSlots, indexHits_out, slotCapacity)) { // if found hits
					indexHits_out.push_back(checkIdx); // add self
					return true; // return successful hit search
				}
			}
			return false; // doesnt fit
		}
		else {
			return false; // doesnt fit
		}
	}

	bool Bucket::findItemMatch(std::vector<int>& indexList)
	{
		if (items.size() == 0)
			return false;
		const int gamemodeSlots[static_cast<uint8_t>(MatchmakeGamemodeType::LENGTH)] = { 4, 8, 8, 8 };
		//const int gamemodeTeams[static_cast<uint8_t>(MatchmakeGamemodeType::LENGTH)] = { 1, 1, 2, 4 };
		//const int gamemodeSlotsInTeam[static_cast<uint8_t>(MatchmakeGamemodeType::LENGTH)] = { 4, 8, 4, 2 };

		const int typeAsIdx = static_cast<uint8_t>(type);
		const int slotCount = gamemodeSlots[typeAsIdx];
		//const int teamCount = gamemodeTeams[typeAsIdx];
		//const int slotInTeamCount = gamemodeSlotsInTeam[typeAsIdx];

		// calc indices slot capacity
		std::vector<int> slotCapacity;
		slotCapacity.resize(items.size());
		int idxMaxAcc = 0;
		for (int i = (int)items.size() - 1; i >= 0; i--)
		{
			idxMaxAcc += items[i].count;
			slotCapacity[i] = idxMaxAcc;
		}
		// find match
		indexList.clear();
		indexList.reserve(slotCount);
		for (size_t i = 0; i < items.size(); i++)
		{
			bool check = recursive_checkHits((int)i, slotCount, indexList, slotCapacity);
			if (check)
				return true;
		}
		return false;
	}

}