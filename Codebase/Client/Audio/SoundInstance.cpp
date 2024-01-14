#include "pch.h"
#include "SoundInstance.h"
#include "AudioDebug.h"

#include "ErrorLogger.h"		// Temp

SoundInstance::SoundInstance(const SoundData& data, ALuint buffer, SoundID id)
{
	m_data = data;
	m_id = id;

	alCall(alGenSources, 1, &m_source);
	alCall(alSourcei, m_source, AL_BUFFER, (ALint)buffer);

	alCall(alSourcei, m_source, AL_SOURCE_RELATIVE, true);	// Should be false?


	//ErrorLogger::log("Sound name: " + data.sound);
	//ErrorLogger::log("Buffer " + std::to_string(buffer));
	//ErrorLogger::log("Source: " + std::to_string(m_source));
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

void SoundInstance::applyAttenuation(const float3& listenerPosition)
{
	// Measure the distance between the sound source position and the listeners position
	float3 sourcePos, listenerPos;
	alCall(alGetSource3f, m_source, AL_POSITION, &sourcePos.x, &sourcePos.y, &sourcePos.z);
	sourcePos.z = -sourcePos.z;

	if (!isRelative())
		listenerPos = listenerPosition;

	float distance = float3(listenerPos - sourcePos).Length();


	m_distance = distance; // Temp


	// Use the attenuation model to calculate how the volume should be adjusted based on the distance
	AttenuationModel* model = &m_data.soundAttenuation;
	float attenuationVolume = model->function(distance, model->rolloff, model->offset);

	if (model->clamp)
	{
		if (distance <= model->clampMaxEnd)
			attenuationVolume = model->clampMax;
		else if (distance >= model->clampMinStart)
			attenuationVolume = model->clampMin;
	}

	m_instanceVolume *= attenuationVolume;
}

void SoundInstance::applyMuffle(float maxObstructionDistance)
{
	float obstruction = Clamp<float>(m_obstruction, 0.0f, maxObstructionDistance);
	float pitch = 1.0f - Map(obstruction, 0.0f, maxObstructionDistance, 0.0f, 1.0f - m_data.minObstructionPitch);
	float volumeDecrease = 1.0f - Map(obstruction, 0.0f, maxObstructionDistance, 0.0f, 1.0f - m_data.minObstructionPitch);

	m_instanceVolume *= volumeDecrease;
	m_instancePitch *= pitch;
}

void SoundInstance::printImGuiText(bool deleted)
{
	// TODO: Add a kill button
	// TODO: Don't make a million strings inside the function?

	std::string soundName_str = m_data.sound;
	std::string source_str = "     Source: " + std::to_string(m_source);
	std::string id_str = "     ID: " + std::to_string(m_id);
	std::string state_str = "     State: ";
	std::string instVolume_str = "     Instance Volume: " + std::to_string(m_instanceVolume);
	std::string instPitch_str = "     Instance Pitch: " + std::to_string(m_instancePitch);
	std::string looping_str = "     Looping: ";
	std::string distance_str = "     Distance: " + std::to_string(m_distance);
	std::string obstruction_str = "     Obstruction: " + std::to_string(m_obstruction);
	std::string time_str = "     Time: ";
	std::string effect_str = "     Effects enabled: ";

	if (m_data.effectsEnabled)
		effect_str += "True";
	else
		effect_str += "False";

	if (!deleted)
		m_currentTimeOffset = getTimeOffset();
	time_str += std::to_string(m_currentTimeOffset);

	if (isLooping())
		looping_str += "True";
	else
		looping_str += "False";

	ALenum state;
	alCall(alGetSourcei, m_source, AL_SOURCE_STATE, &state);

	switch (state)
	{
	case AL_INITIAL:
		state_str += "Initial, " + std::to_string(state);
		break;

	case AL_PLAYING:
		state_str += "Playing, " + std::to_string(state);
		break;

	case AL_PAUSED:
		state_str += "Paused, " + std::to_string(state);
		break;

	case AL_STOPPED:
		state_str += "Stopped, " + std::to_string(state);
		break;

	default:
		state_str += "Uknown, " + std::to_string(state);
	}

	//if (ImGui::TreeNode(soundName_str.c_str())) {

	ImGui::Text(soundName_str.c_str());
	ImGui::Text(source_str.c_str());
	//ImGui::Text(id_str.c_str());
	if (!deleted)
		ImGui::Text(state_str.c_str());
	ImGui::Text(instVolume_str.c_str());
	ImGui::Text(instPitch_str.c_str());
	//ImGui::Text(looping_str.c_str());
	ImGui::Text(obstruction_str.c_str());
	ImGui::Text(distance_str.c_str()); 
	ImGui::Text(time_str.c_str());
	ImGui::Text(effect_str.c_str());

		//ImGui::TreePop();
	//}
}

bool SoundInstance::updateDeleteTimer(float dt)
{
	bool timerFinished = false;

	m_debugDeleteTimer -= dt;
	if (m_debugDeleteTimer <= 0.0f)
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
	}
}

void SoundInstance::play()
{
	alCall(alSourcePlay, m_source);
}

void SoundInstance::pause()
{
	alCall(alSourcePause, m_source);
}

void SoundInstance::stop()
{
	alCall(alSourceStop, m_source);
}

ALuint SoundInstance::getSource() const
{
	return m_source;
}

ALenum SoundInstance::getState() const
{
	ALenum state;
	alCall(alGetSourcei, m_source, AL_SOURCE_STATE, &state);

	return state;
}

void SoundInstance::setLooping(bool looping)
{
	m_data.looping = looping;
	alCall(alSourcei, m_source, AL_LOOPING, looping);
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
	float3 position;

	alCall(alGetSource3f, m_source, AL_POSITION, &position.x, &position.y, &position.z);
	position.z = -position.z;

	return position;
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

void SoundInstance::setEffects(bool enable)
{
	m_data.effectsEnabled = true;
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

bool SoundInstance::isLooping() const
{
	return m_data.looping;	// Change this function and use al call to get is looping?
}

bool SoundInstance::isRelative() const
{
	ALint relative = 0;
	alCall(alGetSourcei, m_source, AL_SOURCE_RELATIVE, &relative);

	return (bool)relative;
}

bool SoundInstance::isEffectsEnabled() const
{
	return m_data.effectsEnabled;
}

void SoundInstance::setObstruction(float obstruction)
{
	m_obstruction = obstruction;
}
