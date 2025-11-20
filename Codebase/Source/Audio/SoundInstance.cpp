#include "pch.h"
#include "SoundInstance.h"
#include "AudioDebug.h"

SoundInstance::SoundInstance(const SoundData& data, ALuint buffer, std::shared_ptr<SoundID> id)
{
	m_data = data;
	m_id = id;

	alCall(alGenSources, 1, &m_source);
	setBuffer(buffer);
}




void SoundInstance::startPlaying()
{
	m_startPlaying = false;
	alCall(alSourcePlay, m_source);
}

void SoundInstance::clearModifiers(float masterVolume, float effectsVolume, float musicVolume)
{
	float volume = m_data.volume * masterVolume;

	if (m_data.type == SoundType::Effect)
		volume *= effectsVolume;
	else
		volume *= musicVolume;

	m_instanceVolume = volume;
	m_instancePitch = m_data.pitch;
}

float SoundInstance::getAttenuation(const float3& listenerPosition)
{
	// Measure the distance between the sound source position and the listeners position
	float3 sourcePos, listenerPos;
	sourcePos = getPosition();

	if (!isRelative())
		listenerPos = listenerPosition;

	m_distance = float3(listenerPos - sourcePos).Length();

	// Use the attenuation model to calculate how the volume should be adjusted based on the distance
	AttenuationModel* model = &m_data.soundAttenuation;
	float attenuationVolume = model->calc(m_distance);

	return attenuationVolume;
}

void SoundInstance::applyMuffle(float& volume, float& pitch)
{
	float obstruction = Clamp<float>(m_obstruction, 0.0f, m_maxObstructionDistance);
	pitch *= 1.0f - Map(obstruction, 0.0f, m_maxObstructionDistance, 0.0f, 1.0f - m_data.minObstructionPitch);
	volume *= 1.0f - Map(obstruction, 0.0f, m_maxObstructionDistance, 0.0f, 1.0f - m_data.minObstructionPitch);
}

void SoundInstance::updateFadeInOut(float dt)
{
	if (m_maxFadeInTime > 0.0)
	{
		m_currentFadeInTime = Clamp<double>(m_currentFadeInTime - dt, 0, m_maxFadeInTime);
		float fadeVolume = 1 - (float)(m_currentFadeInTime / m_maxFadeInTime);
		m_instanceVolume *= fadeVolume;

		if (m_currentFadeInTime <= 0.0)
		{
			m_currentFadeInTime = 0.0;
			m_maxFadeInTime = 0.0;
		}
	}

	if (m_maxFadeOutTime > 0.0)
	{
		m_currentFadeOutTime = Clamp<double>(m_currentFadeOutTime - dt, 0, m_maxFadeOutTime);
		float fadeVolume = (float)(m_currentFadeOutTime / m_maxFadeOutTime);
		m_instanceVolume *= fadeVolume;

		if (m_currentFadeOutTime <= 0.0)
		{
			m_currentFadeOutTime = 0.0;
			m_maxFadeOutTime = 0.0;
			stop();
		}
	}
}

bool SoundInstance::updateDeleteTimer(float dt)
{
	bool timerFinished = false;

	m_debugDeleteTimer -= dt;
	if (m_debugDeleteTimer <= 0.0)
	{
		timerFinished = true;
	}

	return timerFinished;
}




SoundInstance::~SoundInstance()
{

}

void SoundInstance::release()
{
	if (m_source != 0)
	{
		alCall(alSourceStop, m_source);
		alCall(alSource3i, m_source, AL_AUXILIARY_SEND_FILTER, 1, 0, NULL);
		alCall(alSourcei, m_source, AL_BUFFER, 0);
		alCall(alDeleteSources, 1, &m_source);

		m_source = 0;
		*m_id = -1;
	}
}




void SoundInstance::update(float dt, const float3& listenerPos, float masterVolume, float effectsVolume, float musicVolume, int instanceCount)
{
	m_currentTimeOffset = getTimeOffset();

	if (m_occlusionUpdateTimer > 0.0f)
	{
		m_occlusionUpdateTimer -= dt;
	}

	// Reset the effects applied on the sound data from the previous frame
	clearModifiers(masterVolume, effectsVolume, musicVolume);

	// Reduce volume when multiple instances of the same sound are playing to prevent volume stacking
	// Ensure instanceCount is at least 1 to avoid division by zero
	int safeInstanceCount = instanceCount > 0 ? instanceCount : 1;
	if (safeInstanceCount > 1)
	{
		m_instanceVolume /= static_cast<float>(safeInstanceCount);
	}

	if (m_data.effectsEnabled)
	{
		float environmentEffectVolume = 1.0f, environmentEffectPitch = 1.0f;

		// Sets volume based on distance from the sound to the listener
		environmentEffectVolume *= getAttenuation(listenerPos);

		// Muffles the sound based on how much wall is between the sound
		// and the listener
		if (m_obstruction > 0.0f)
		{
			applyMuffle(environmentEffectVolume, environmentEffectPitch);
		}

		if (m_data.cullingEnabled && environmentEffectVolume < m_data.cullingThreshold)
		{
			stop();
			m_haveBeenCulled = true;
		}

		m_instanceVolume *= environmentEffectVolume;
		m_instancePitch *= environmentEffectPitch;
	}

	updateFadeInOut(dt);

	// Update volume and pitch based on the result from attenuation, muffle, and fade.
	float gain = Map(m_instanceVolume, 0.0f, 1.0f, getMinGain(), getMaxGain());
	alCall(alSourcef, m_source, AL_GAIN, gain);
	alCall(alSourcef, m_source, AL_PITCH, m_instancePitch);
	
	if (m_startPlaying)
	{
		startPlaying();
	}
}

bool SoundInstance::removeSound() const
{
	ALenum state = getState();
	return state == AL_STOPPED || (!m_startPlaying && state == AL_INITIAL) || m_haveBeenCulled;
}

bool SoundInstance::printImGuiText(DebugPrintData& imGuiDebugData, bool deleted)
{
	bool removeSound = false;

	imGuiDebugData.soundName = m_data.sound;
	imGuiDebugData.type.label = "     Type: ";
	imGuiDebugData.source.label = "     Source: " + std::to_string(m_source);
	imGuiDebugData.id.label = "     Index: " + std::to_string(*m_id);
	imGuiDebugData.state.label = "     State: ";
	imGuiDebugData.instVolume.label = "     Instance Volume: " + std::to_string(m_instanceVolume);
	imGuiDebugData.instPitch.label = "     Instance Pitch: " + std::to_string(m_instancePitch);
	imGuiDebugData.looping.label = "     Looping: ";
	imGuiDebugData.distance.label = "     Distance: " + std::to_string(m_distance);
	imGuiDebugData.position.label = "     Position: (" + std::to_string(m_data.position.x) + ", " + std::to_string(m_data.position.y) + ", " + std::to_string(m_data.position.z) + ")";
	imGuiDebugData.relative.label = "     Relative position: ";
	imGuiDebugData.obstruction.label = "     Obstruction: " + std::to_string(m_obstruction);
	imGuiDebugData.time.label = "     Time: ";
	imGuiDebugData.effect.label = "     Effects enabled: ";
	imGuiDebugData.culled.label = "     Culled: ";

	if (m_haveBeenCulled)
		imGuiDebugData.culled.label += "True";
	else
		imGuiDebugData.culled.label += "False";

	if (m_data.effectsEnabled)
		imGuiDebugData.effect.label += "True";
	else
		imGuiDebugData.effect.label += "False";

	imGuiDebugData.time.label += std::to_string(m_currentTimeOffset);

	if (!deleted && isLooping())
		imGuiDebugData.looping.label += "True";
	else
		imGuiDebugData.looping.label += "False";

	if (m_data.relative)
		imGuiDebugData.relative.label += "True";
	else
		imGuiDebugData.relative.label += "False";

	switch (m_data.type)
	{
	case SoundType::Effect:
		imGuiDebugData.type.label += "Effect";
		break;
	case SoundType::Music:
		imGuiDebugData.type.label += "Music";
		break;
	default:
		imGuiDebugData.type.label += "Unkown";
		break;
	}

	ALenum state;
	if (deleted)
	{
		imGuiDebugData.state.label += "Deleted";
	}
	else
	{
		alCall(alGetSourcei, m_source, AL_SOURCE_STATE, &state);

		switch (state)
		{
		case AL_INITIAL:
			imGuiDebugData.state.label += "Initial";
			break;

		case AL_PLAYING:
			imGuiDebugData.state.label += "Playing";
			break;

		case AL_PAUSED:
			imGuiDebugData.state.label += "Paused";
			break;

		case AL_STOPPED:
			imGuiDebugData.state.label += "Stopped";
			break;

		default:
			imGuiDebugData.state.label += "Unkown";
		}
	}


	if (ImGui::Button("Remove"))
	{
		removeSound = true;
	}
	ImGui::SameLine();
	ImGui::Text(imGuiDebugData.soundName.c_str());

	if (imGuiDebugData.type.show)
		ImGui::Text(imGuiDebugData.type.label.c_str());
	if (imGuiDebugData.source.show)
		ImGui::Text(imGuiDebugData.source.label.c_str());
	if (imGuiDebugData.id.show)
		ImGui::Text(imGuiDebugData.id.label.c_str());
	if (imGuiDebugData.state.show)
		ImGui::Text(imGuiDebugData.state.label.c_str());
	if (imGuiDebugData.looping.show)
		ImGui::Text(imGuiDebugData.looping.label.c_str());
	if (imGuiDebugData.instVolume.show)
		ImGui::Text(imGuiDebugData.instVolume.label.c_str());
	if (imGuiDebugData.instPitch.show)
		ImGui::Text(imGuiDebugData.instPitch.label.c_str());
	if (imGuiDebugData.obstruction.show)
		ImGui::Text(imGuiDebugData.obstruction.label.c_str());
	if (imGuiDebugData.distance.show)
		ImGui::Text(imGuiDebugData.distance.label.c_str());
	if (imGuiDebugData.position.show)
		ImGui::Text(imGuiDebugData.position.label.c_str());
	if (imGuiDebugData.relative.show)
		ImGui::Text(imGuiDebugData.relative.label.c_str());
	if (imGuiDebugData.effect.show)
		ImGui::Text(imGuiDebugData.effect.label.c_str());
	if (imGuiDebugData.time.show)
		ImGui::Text(imGuiDebugData.time.label.c_str());
	if (imGuiDebugData.culled.show)
		ImGui::Text(imGuiDebugData.culled.label.c_str());

	return removeSound;
}



void SoundInstance::pause()
{
	m_startPlaying = false;
	alCall(alSourcePause, m_source);
}

void SoundInstance::stop()
{
	m_startPlaying = false;
	alCall(alSourceStop, m_source);
}

ALenum SoundInstance::getState() const
{
	ALenum state;
	alCall(alGetSourcei, m_source, AL_SOURCE_STATE, &state);

	return state;
}

void SoundInstance::setTimeOffset(float time)
{
	alCall(alSourcef, m_source, AL_SEC_OFFSET, time);
}

float SoundInstance::getTimeOffset() const
{
	float time = 0.0;
	alCall(alGetSourcef, m_source, AL_SEC_OFFSET, &time);
	return time;
}

void SoundInstance::setBuffer(ALuint buffer)
{
	alCall(alSourcei, m_source, AL_BUFFER, (ALint)buffer);
}

ALuint SoundInstance::getBuffer() const
{
	ALint buffer = 0;
	alCall(alGetSourcei, m_source, AL_BUFFER, &buffer);
	return (ALuint)buffer;
}

void SoundInstance::setLooping(bool looping)
{
	alCall(alSourcei, m_source, AL_LOOPING, looping);
}

bool SoundInstance::isLooping() const
{
	ALint looping = false;
	alCall(alGetSourcei, m_source, AL_LOOPING, &looping);
	return (bool)looping;
}

bool SoundInstance::isPlaying() const
{
	bool playing = false;
	ALint state;

	alCall(alGetSourcei, m_source, AL_SOURCE_STATE, &state);

	if (state == AL_PLAYING)
		playing = true;

	return playing;
}

bool SoundInstance::isActive() const
{
	ALint state;
	alCall(alGetSourcei, m_source, AL_SOURCE_STATE, &state);
	return state == AL_PLAYING || m_startPlaying;
}

bool SoundInstance::isRelative() const
{
	ALint relative = 0;
	alCall(alGetSourcei, m_source, AL_SOURCE_RELATIVE, &relative);

	return (bool)relative;
}

void SoundInstance::setGainRange(float minGain, float maxGain)
{
	alCall(alSourcef, m_source, AL_MAX_GAIN, maxGain);
	alCall(alSourcef, m_source, AL_MIN_GAIN, minGain);
}

float SoundInstance::getMinGain() const
{
	ALfloat minGain = 0.0f;
	alCall(alGetSourcef, m_source, AL_MIN_GAIN, &minGain);
	return (float)minGain;
}

float SoundInstance::getMaxGain() const
{
	ALfloat maxGain = 2.0f;
	alCall(alGetSourcef, m_source, AL_MAX_GAIN, &maxGain);
	return (float)maxGain;
}



void SoundInstance::play()
{
	m_startPlaying = true;
}

ALuint SoundInstance::getSource() const
{
	return m_source;
}


void SoundInstance::setType(SoundType type)
{
	m_data.type = type;
}

SoundType SoundInstance::getType() const
{
	return m_data.type;
}

void SoundInstance::setVolume(float volume)
{
	m_data.volume = volume;
}

float SoundInstance::getVolume() const
{
	return m_data.volume;
}

void SoundInstance::setPitch(float pitch)
{
	m_data.pitch = pitch;
}

float SoundInstance::getpitch() const
{
	return m_data.pitch;
}

void SoundInstance::setPosition(float3 position, bool relative)
{
	m_data.position = position;
	m_data.relative = relative;

	alCall(alSourcei, m_source, AL_SOURCE_RELATIVE, relative);
	alCall(alSource3f, m_source, AL_POSITION, position.x, position.y, -position.z);
}

float3 SoundInstance::getPosition() const
{
	return m_data.position;
}

std::string SoundInstance::getSoundName()
{
	return m_data.sound;
}


void SoundInstance::setAttenuation(const AttenuationModel& model)
{
	m_data.soundAttenuation = model;
	m_data.effectsEnabled = true;
}

void SoundInstance::setOcclusionMuffle(float minVolume, float minPitch)
{
	m_data.minObstructionVolume = minVolume;
	m_data.minObstructionPitch = minPitch;
	m_data.effectsEnabled = true;
}

void SoundInstance::setObstruction(float obstruction)
{
	m_obstruction = obstruction;
}

void SoundInstance::setEffects(bool enable)
{
	m_data.effectsEnabled = true;
}

bool SoundInstance::isEffectsEnabled() const
{
	return m_data.effectsEnabled;
}

void SoundInstance::setCulling(bool enable)
{
	m_data.cullingEnabled = enable;
}

bool SoundInstance::isCullingEnabled() const
{
	return m_data.cullingEnabled;
}

void SoundInstance::setCullingThreshold(float threshold)
{
	m_data.cullingThreshold = threshold;
}

float SoundInstance::getCullingThreshold() const
{
	return m_data.cullingThreshold;
}

void SoundInstance::setOcclusionTimer(double time)
{
	m_occlusionUpdateTimer = time;
}

double SoundInstance::getOcclusionTimer() const
{
	return m_occlusionUpdateTimer;
}

void SoundInstance::startFadeIn(double time)
{
	m_maxFadeInTime = time;
	m_currentFadeInTime = time;
}

void SoundInstance::startFadeOut(double time)
{
	m_maxFadeOutTime = time;
	m_currentFadeOutTime = time;
}
