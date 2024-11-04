#include "pch.h"
#include "Taggable.h"

void Taggable::attachTag(Tag tag)
{
	m_bitMask[tag] = true;
}

void Taggable::removeTag(Tag tag)
{
	m_bitMask[tag] = false;
}

bool Taggable::hasTag(Tag tag) const
{
	return m_bitMask[tag];
}

Taggable::Taggable()
{
	m_bitMask.resize(Tag::NrOfTags, false);
}
