#include "pch.h"
#include "SoundInstance.h"
#include "AudioDebug.h"

SoundInstance::SoundInstance(const SoundData& data, ALuint buffer, std::shared_ptr<SoundID> id)
{
	m_data = data;
	m_id = id;

	alCall(alGenSources, 1, &m_source);
	alCall(alSourcei, m_source, AL_BUFFER, (ALint)buffer);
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

void SoundInstance::updateFadeInOut(double dt)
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
		}
	}
}

bool SoundInstance::printImGuiText(ImGuiMessageData& imGuiDebugPrint, bool deleted)
{
	bool removeSound = false;

	imGuiDebugPrint.soundName = m_data.sound;
	imGuiDebugPrint.source.label =		"     Source: " + std::to_string(m_source);
	imGuiDebugPrint.id.label =			"     Index: " + std::to_string(*m_id);
	imGuiDebugPrint.state.label =		"     State: ";
	imGuiDebugPrint.instVolume.label =	"     Instance Volume: " + std::to_string(m_instanceVolume);
	imGuiDebugPrint.instPitch.label =	"     Instance Pitch: " + std::to_string(m_instancePitch);
	imGuiDebugPrint.looping.label =		"     Looping: ";
	imGuiDebugPrint.distance.label =	"     Distance: " + std::to_string(m_distance);
	imGuiDebugPrint.position.label =	"     Position: (" + std::to_string(m_data.position.x) + ", " + std::to_string(m_data.position.y) + ", " + std::to_string(m_data.position.z) + ")";
	imGuiDebugPrint.obstruction.label =	"     Obstruction: " + std::to_string(m_obstruction);
	imGuiDebugPrint.time.label =		"     Time: ";
	imGuiDebugPrint.effect.label =		"     Effects enabled: ";

	if (m_data.effectsEnabled)
		imGuiDebugPrint.effect.label += "True";
	else
		imGuiDebugPrint.effect.label += "False";

	if (!deleted)
		m_currentTimeOffset = getTimeOffset();
	imGuiDebugPrint.time.label += std::to_string(m_currentTimeOffset);

	if (!deleted && isLooping())
		imGuiDebugPrint.looping.label += "True";
	else
		imGuiDebugPrint.looping.label += "False";

	ALenum state;
	if (deleted)
	{
		imGuiDebugPrint.state.label += "Deleted";
	}
	else
	{
		alCall(alGetSourcei, m_source, AL_SOURCE_STATE, &state);

		switch (state)
		{
		case AL_INITIAL:
			imGuiDebugPrint.state.label += "Initial";
			break;

		case AL_PLAYING:
			imGuiDebugPrint.state.label += "Playing";
			break;

		case AL_PAUSED:
			imGuiDebugPrint.state.label += "Paused";
			break;

		case AL_STOPPED:
			imGuiDebugPrint.state.label += "Stopped";
			break;

		default:
			imGuiDebugPrint.state.label += "Unkown";
		}
	}


	if (ImGui::Button("Remove"))
	{
		removeSound = true;
	}
	ImGui::SameLine();
	ImGui::Text(imGuiDebugPrint.soundName.c_str());

	if (imGuiDebugPrint.source.show)
		ImGui::Text(imGuiDebugPrint.source.label.c_str());
	if (imGuiDebugPrint.id.show)
		ImGui::Text(imGuiDebugPrint.id.label.c_str());
	if (imGuiDebugPrint.state.show)
		ImGui::Text(imGuiDebugPrint.state.label.c_str());
	if (imGuiDebugPrint.looping.show)
		ImGui::Text(imGuiDebugPrint.looping.label.c_str());
	if (imGuiDebugPrint.instVolume.show)
		ImGui::Text(imGuiDebugPrint.instVolume.label.c_str());
	if (imGuiDebugPrint.instPitch.show)
		ImGui::Text(imGuiDebugPrint.instPitch.label.c_str());
	if (imGuiDebugPrint.obstruction.show)
		ImGui::Text(imGuiDebugPrint.obstruction.label.c_str());
	if (imGuiDebugPrint.distance.show)
		ImGui::Text(imGuiDebugPrint.distance.label.c_str());
	if (imGuiDebugPrint.position.show)
		ImGui::Text(imGuiDebugPrint.position.label.c_str());
	if (imGuiDebugPrint.effect.show)
		ImGui::Text(imGuiDebugPrint.effect.label.c_str());
	if (imGuiDebugPrint.time.show)
		ImGui::Text(imGuiDebugPrint.time.label.c_str());

	return removeSound;
}

bool SoundInstance::updateDeleteTimer(double dt)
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

void SoundInstance::setObstruction(float obstruction)
{
	m_obstruction = obstruction;
}
