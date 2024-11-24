#pragma once

class Taggable
{
public:
	enum Tag {
		Tag_Pushable,
		Tag_Hitable,
		Tag_IconDrawable,
		Tag_NotSticky,
		Tag_IsBot,
		Tag_TerrainCollision,
		NrOfTags
	};
private:
	std::vector<bool> m_bitMask;

public:
	void attachTag(Tag tag);
	void removeTag(Tag tag);
	bool hasTag(Tag tag) const;

	Taggable();
};

