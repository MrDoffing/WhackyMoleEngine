#pragma once
#include "SimpleDirectX.h"
#include "ParticleCache.h"
#include "GameObject.h"

#define PATH_PSD "Assets/ParticleSystemPresets/"
#define PATHPSD_ENDING "psd"

class ParticleSystem : public GameObject
{
private:
	std::string m_loadedPreset = "";
	std::vector<Emitter> m_emitters;

	int m_selectedCache = -1;
	std::vector<std::shared_ptr<ParticleCache>> m_caches;
	int m_cacheIDCounter = 0;

private:

	static std::string presetNameToPath(std::string presetName);
	std::shared_ptr<ParticleCache> createCache();
	void deleteCache(size_t idx);

	void read(std::ifstream& file);
	void write(std::ofstream& file);

	void _draw(const float4x4& matrix) override;

public:
	DirectX::BoundingBox getLocalBoundingBox() const override;

	void update(double dt) override;

	void imgui_properties();

	void clear();

	bool loadPreset(std::string presetName);
	bool storePreset(std::string presetName);

	ParticleSystem();
};

