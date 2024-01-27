#pragma once
#include "SoundData.h"

class SoundInstance
{
private:
	friend class AudioController;

	struct ImGuiMessageData
	{
		std::string soundName;
		std::string source =		"     Source: ";
		std::string id =			"     ID: ";
		std::string state =			"     State: ";
		std::string instVolume =	"     Instance Volume: ";
		std::string instPitch =		"     Instance Pitch: ";
		std::string looping =		"     Looping: ";
		std::string distance =		"     Distance: ";
		std::string position =		"     Position: ";
		std::string obstruction =	"     Obstruction: ";
		std::string time =			"     Time: ";
		std::string effect =		"     Effects enabled: ";
	};

	SoundData m_data;

	std::shared_ptr<SoundID> m_id;
	ALuint m_source = 0;
	float m_instanceVolume = 1.0f;
	float m_instancePitch = 1.0f;

	float m_obstruction = 0.0f;

	double m_debugDeleteTimer = 5.0f; // Used for debuging
	float m_distance = 0.0f; // Temp
	float m_currentTimeOffset = 0.0f; // Temp?

	double m_currentFadeInTime = 0.0f;
	double m_maxFadeInTime = 0.0f;
	double m_currentFadeOutTime = 0.0f;
	double m_maxFadeOutTime = 0.0f;

	SoundInstance(const SoundData& data, ALuint buffer, std::shared_ptr<SoundID> id);

	void clearModifiers(float masterVolume, float effectsVolume, float musicVolume);
	void applyAttenuation(const float3& listenerPosition);
	void applyMuffle(float maxObstructionDistance);
	void updateFadeInOut(double dt);

	void printImGuiText(ImGuiMessageData& imGuiDebugPrint, bool simpleView, bool deleted);
	bool updateDeleteTimer(double dt);

public:

	~SoundInstance();
	void release();

	void play();
	void pause();
	void stop();
	ALuint getSource() const;
	ALenum getState() const;
	void setLooping(bool looping);
	void setTimeOffset(float time);
	float getTimeOffset() const;

	void setVolume(float volume);
	float getVolume() const;
	void setPitch(float pitch);
	float getpitch() const;
	void setPosition(float3 position, bool relative);
	float3 getPosition() const;
	void setAttenuation(const AttenuationModel& model);
	void setOcclusionMuffle(float minVolume, float minPitch);
	void setEffects(bool enable);
	bool isPlaying() const;
	bool isLooping() const;
	bool isRelative() const;
	bool isEffectsEnabled() const;

	void startFadeIn(double time);
	void startFadeOut(double time);

	void setObstruction(float obstruction); // make private and EnvironmentalAudioManager frien of SoundInstance?

};

