#pragma once

class Taggable
{
public:
	enum Tag {
		Tag_Dynamite,
		Tag_DepositStation,
		Tag_MineralShard,
		Tag_Pushable,
		NrOfTags
	};
private:
	std::vector<bool> m_bitMask;

public:
	void attachTag(Tag tag);
	bool hasTag(Tag tag) const;

	Taggable();
};

