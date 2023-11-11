#pragma once
#include "NetworkUtility.h"
#include "GameClientConnection.h"
#include "ClientGroup.h"

namespace Matchmaking {

	struct ClientItem {
		MatchmakingSearchInfo info;
		float timeInQueue = 0.f;
		std::shared_ptr<GameClientConnection> client;
		ClientID id = CLIENT_ID_NULL;
	};
	struct GroupItem {
		MatchmakingSearchInfo info;
		float timeInQueue = 0.f;
		std::shared_ptr<ClientGroup> group;
		int groupSize = 0;
		GroupID id = GROUP_ID_NULL;
	};

	enum class BucketItemType : uint8_t {
		Client,
		Group
	};
	struct BucketItem {
		MatchmakingSearchInfo info;
		BucketItemType type;
		ClientID cid; // group or client id
		GroupID gid; // group or client id
		int count;
		float timeInQueue;
		float priority = 0;
		void calcPriority();
		BucketItem(const ClientItem& mmClient);
		BucketItem(const GroupItem& mmGroup);
	};
	struct Bucket {
		MatchmakeGamemodeType type;
		std::vector<BucketItem> items;
		bool recursive_checkHits(int checkIdx, int openSlots, std::vector<int>& indexHits_out, const std::vector<int>& slotCapacity);
		bool findItemMatch(std::vector<int>& indexList);
		Bucket(MatchmakeGamemodeType type) : type(type) {}
	};

	struct BucketMatchmakeState {
		bool hasMatch = false;
		std::vector<int> indexList;
	};
	static auto bucketItemSortFunc_descending = [](const void* a, const void* b) {
		const Matchmaking::BucketItem* va = static_cast<const Matchmaking::BucketItem*>(a);
		const Matchmaking::BucketItem* vb = static_cast<const Matchmaking::BucketItem*>(b);
		float diff = vb->priority - va->priority;
		return int(diff > 0 ? 1 : (diff < 0 ? -1 : 0));
	};

}