#pragma once
#include "SimpleDirectX.h"
#include "ParticleCache.h"
#include "GameObject.h"

#define PATH_PSD "Assets/ParticleSystemPresets/"
#define PATHPSD_ENDING "psd"

class ParticleSystem : public GameObject
{
private:
	std::string m_loadedPreset = ""; // name of loaded preset, null if not loaded
	std::vector<Emitter> m_emitters; // source emitters

	int m_selectedCache = -1; // index of selected cache (imgui variable)
	std::vector<std::shared_ptr<ParticleCache>> m_caches;
	int m_cacheIDCounter = 0; // count number of created caches (used to create unique names)

private:
	/* Convert preset name to complete path */
	static std::string presetNameToPath(std::string presetName);
	/* Create new cache. Will set unique name and link to scene. */
	std::shared_ptr<ParticleCache> createCache();
	/* Remove cache and all emitter referring to the cache */
	void deleteCache(size_t idx);

	void read(std::ifstream& file);
	void write(std::ofstream& file);

	void _draw(const float4x4& matrix) override;

public:
	/* Returns reference to cache with specific identifier */
	std::shared_ptr<ParticleCache> getCache(std::string identifier);
	DirectX::BoundingBox getLocalBoundingBox() const override;

	void update(double dt) override;

	void imgui_properties();

	void clear();

	/* Loads particle system from file */
	bool loadPreset(std::string presetName);
	/* Stores particle system structure to file */
	bool storePreset(std::string presetName);

	ParticleSystem();
};

