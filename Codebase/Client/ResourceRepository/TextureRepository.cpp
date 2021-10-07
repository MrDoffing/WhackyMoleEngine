#include "pch.h"
#include "TextureRepository.h"

TextureRepository TextureRepository::m_this;

TextureRepository::TextureRepository() : ResourceRepository<TextureResource>(TEXTURE_PATH)
{
}

TextureRepository* TextureRepository::getInstance()
{
	return &m_this;
}
