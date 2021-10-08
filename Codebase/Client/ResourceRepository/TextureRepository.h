#pragma once
#include "ResourceRepository.h"
#include "SimpleDirectX.h"

#define TEXTURE_PATH "Assets/Textures/"

/* Container for holding and reading shared texture resources */
struct TextureResource : public LoadableResource {
	Texture m_texture;
	bool _read(std::string path) override 
	{
		return m_texture.load(path);
	}
};

/*
Singelton class.
Manages shared texture resources.
*/
class TextureRepository : public ResourceRepository<TextureResource>
{
private:
	static TextureRepository m_this;

	TextureRepository();

public:
	static TextureRepository* getInstance();

};

