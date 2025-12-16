#pragma once
#include "SoundData.h"

class SoundInstance
{
private:
	friend class AudioController;

	struct PrintEntry
	{
		bool show = false;
		std::string label;
	};

	struct DebugPrintData
	{
		std::string soundName;
		PrintEntry type;
		PrintEntry source;
		PrintEntry id;
		PrintEntry state;
		PrintEntry instVolume;
		PrintEntry instPitch;
		PrintEntry looping;
		PrintEntry distance;
		PrintEntry position;
		PrintEntry relative;
		PrintEntry obstruction;
		PrintEntry time;
		PrintEntry effect;
		PrintEntry culled;
	};

	SoundData m_data;

	std::shared_ptr<SoundID> m_id;
	ALuint m_source = 0;
	float m_instanceVolume = 1.0f;
	float m_instancePitch = 1.0f;
	bool m_startPlaying = false;

	float m_obstruction = 0.0f;
	float m_maxObstructionDistance = 8.0f;

	double m_occlusionUpdateTimer = 0.0;
	double m_debugDeleteTimer = 5.0;
	float m_distance = 0.0f;
	float m_currentTimeOffset = 0.0f;
	bool m_haveBeenCulled = false;

	double m_currentFadeInTime = 0.0f;
	double m_maxFadeInTime = 0.0f;
	double m_currentFadeOutTime = 0.0f;
	double m_maxFadeOutTime = 0.0f;

	void startPlaying();
	void clearModifiers(float masterVolume, float effectsVolume, float musicVolume);
	float getAttenuation(const float3& listenerPosition);
	void applyMuffle(float& volume, float& pitch);
	void updateFadeInOut(float dt);
	bool updateDeleteTimer(float dt);

	SoundInstance(const SoundData& data, ALuint buffer, std::shared_ptr<SoundID> id);

public:

	~SoundInstance();
	void release();

	void update(float dt, const float3& listenerPos, float masterVolume, float effectsVolume, float musicVolume, int instanceCount = 1);
	bool removeSound() const;
	bool printImGuiText(DebugPrintData& imGuiDebugData, bool deleted);

	// OpenAL calls
	void pause();
	void stop();
	ALenum getState() const;
	void setTimeOffset(float time);
	float getTimeOffset() const;
	void setBuffer(ALuint buffer);
	ALuint getBuffer() const;
	void setLooping(bool looping);
	bool isLooping() const;
	bool isPlaying() const;
	bool isActive() const;  // Returns true if playing or about to start playing
	bool isRelative() const;
	void setGainRange(float minGain, float maxGain);
	float getMinGain() const;
	float getMaxGain() const;

	// SoundData and member variables
	void play();
	ALuint getSource() const;
	void setType(SoundType type);
	SoundType getType() const;
	void setVolume(float volume);
	float getVolume() const;
	void setPitch(float pitch);
	float getpitch() const;
	void setPosition(float3 position, bool relative);
	float3 getPosition() const;
	std::string getSoundName();
	void setAttenuation(const AttenuationModel& model);
	void setOcclusionMuffle(float minVolume, float minPitch);
	void setObstruction(float obstruction);
	void setEffects(bool enable);
	bool isEffectsEnabled() const;
	void setCulling(bool enable);
	bool isCullingEnabled() const;
	void setCullingThreshold(float threshold);
	float getCullingThreshold() const;
	void setOcclusionTimer(double time);
	double getOcclusionTimer() const;
	void startFadeIn(double time);
	void startFadeOut(double time);
};

