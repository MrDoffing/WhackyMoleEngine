#pragma once
#include "ResourceRepository.h"
#include "SimpleDirectX.h"

#define TEXTURE_PATH "Assets/Textures/"

/*
Singelton class.
Manages shared texture resources.
*/
class TextureRepositoryImplementation : public ResourceRepository
{
private:

	ResourcePtr loadResource(std::string path) override {
		Texture* data = new Texture();
		data->load(path);
		return static_cast<ResourcePtr>(data);
	}

public:

	TextureRepositoryImplementation() : ResourceRepository("Texture", TEXTURE_PATH) {}
};
