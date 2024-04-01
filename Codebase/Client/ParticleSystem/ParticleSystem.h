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

	float3 m_previousPosition;
	float3 m_velocity;

	bool m_isEmitting = true;

	bool m_localMarkForDeletion = false;

private:
	/* Returns true if name already exists in cache list */
	bool cacheNameExists(std::string name) const;
	/* Returns unique cache name based on parameter (adds index at end of string) */
	std::string makeCacheNameUnique(std::string name) const;

	/* Convert preset name to complete path */
	static std::string presetNameToPath(std::string presetName);
	/* Create new cache. Will set unique name and link to scene. */
	std::shared_ptr<ParticleCache> createCache();
	/* Remove cache and all emitter referring to the cache */
	void deleteCache(size_t idx);

	// Particle system preset read/write
	void read(std::ifstream& file);
	void write(std::ofstream& file);
	// Scene node read/write
	void read_sceneNode_internal(std::ifstream& file) override;
	void write_sceneNode_internal(std::ofstream& file) override;

	void _draw(const float4x4& matrix) override;

public:
	/* Returns reference to cache with specific identifier */
	std::shared_ptr<ParticleCache> getCache(std::string identifier);
	std::shared_ptr<ParticleCache> getCache(int index);
	size_t getCacheCount() const;
	Emitter& getEmitter(int index);
	size_t getEmitterCount() const;
	DirectX::BoundingBox getLocalBoundingBox() const override;
	/* Returns number of active particles in all caches */
	size_t getActiveParticles() const;

	void setEmitingState(bool state);
	bool isEmiting() const;

	void update(double dt) override;

	void burst();

	void imgui_properties();
	void imgui_edit() override;

	void clear();

	/* Loads particle system from file */
	bool loadPreset(std::string presetName);
	/* Stores particle system structure to file */
	bool storePreset(std::string presetName);

	void markForDeletion() override;

	ParticleSystem();
};

