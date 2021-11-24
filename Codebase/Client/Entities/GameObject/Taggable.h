#pragma once

class Taggable
{
public:
	enum Tag {
		Tag_Pushable,
		Tag_Hitable,
		Tag_IconDrawable,
		NrOfTags
	};
private:
	std::vector<bool> m_bitMask;

public:
	void attachTag(Tag tag);
	bool hasTag(Tag tag) const;

	Taggable();
};

