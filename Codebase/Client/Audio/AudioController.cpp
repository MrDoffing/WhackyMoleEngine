#include "pch.h"
#include "AudioController.h"
#include "ErrorLogger.h"
#include "Graphics.h"
#include "Profiler.h"

AudioController AudioController::m_this;

std::shared_ptr<SoundID> AudioController::createSoundInstance(const SoundData& data)
{
	m_mtx.lock();

	std::shared_ptr<SoundID> id = std::make_shared<SoundID>(-1);
	ALuint buffer = m_audioFileManager.getSoundBuffer(data.sound);

	if (buffer != 0)
	{
		*id = generateID();
		SoundInstance instance(data, buffer, id);

		///////////////////////// Move to a function? //////////////////////
		alCall(alSourcef, instance.m_source, AL_MAX_GAIN, m_maxGain);
		alCall(alSourcef, instance.m_source, AL_MIN_GAIN, m_minGain);

		float volume = m_masterVolume * data.volume;
		if (instance.m_data.type == SoundType::Effect)
			volume *= m_effectsVolume;
		else
			volume *= m_musicVolume;

		float gain = Map(volume, 0.0f, 1.0f, m_minGain, m_maxGain);
		alCall(alSourcef, instance.m_source, AL_GAIN, gain);
		////////////////////////////////////////////////////////////////////

		instance.setPosition(data.position, data.relative);

		m_playlist.push_back(instance);
	}

	m_mtx.unlock();
	return id;
}

void AudioController::deleteSound(unsigned int index)
{
	if (index >= m_playlist.size())
		ErrorLogger::logWarning("(AudioController) deleteSound recived invalid index");
	else
	{
#if DEV_MODE
		m_deletedSounds.push_back(m_playlist[index]);
#endif

		m_playlist[index].release();

		if (index != m_playlist.size() - 1)
		{
			m_playlist[index] = m_playlist.back();
			*m_playlist[index].m_id = index;
		}

		m_playlist.pop_back();
	}
}

void AudioController::getPresentationOrder(const std::vector<SoundInstance>& instances, std::vector<int>& presentationOrder)
{
	bool foundPosition = false;

	for (unsigned int i = 0; i < instances.size(); i++)
	{
		foundPosition = false;

		for (unsigned int j = 0; j < presentationOrder.size(); j++)
		{
			if (instances[i].getSource() < instances[ presentationOrder[j] ].getSource())
			{
				presentationOrder.insert(std::begin(presentationOrder) + j, i);
				foundPosition = true;
				break;
			}
		}

		if (!foundPosition)
		{
			presentationOrder.push_back(i);
		}
	}
}

SoundID AudioController::generateID()
{
	return m_playlist.size();
}

AudioController::AudioController()
{
	
}

AudioController::~AudioController()			// TODO: Change this? There is no garante that AudioDebug is runing when AudioController exits?
{
	flush();
	
	LPALDELETEAUXILIARYEFFECTSLOTS alDeleteAuxiliaryEffectSlots = (LPALDELETEAUXILIARYEFFECTSLOTS)alCallReturn(alGetProcAddress, "alDeleteAuxiliaryEffectSlots");
	LPALAUXILIARYEFFECTSLOTI alAuxiliaryEffectSloti = (LPALAUXILIARYEFFECTSLOTI)alCallReturn(alGetProcAddress, "alAuxiliaryEffectSloti");
	LPALDELETEEFFECTS alDeleteEffects = (LPALDELETEEFFECTS)alCallReturn(alGetProcAddress, "alDeleteEffects");

	alCall(alAuxiliaryEffectSloti, m_effectSlot, AL_EFFECTSLOT_EFFECT, NULL);
	alCall(alDeleteEffects, 1, &m_effect);
	alCall(alDeleteAuxiliaryEffectSlots, 1, &m_effectSlot);

	m_audioFileManager.clearSoundLibrary();

	alcCall(m_audioDevice, alcMakeContextCurrent, nullptr);
	alcCall(m_audioDevice, alcDestroyContext, m_audioContext);
	alcCloseDevice(m_audioDevice);
}

AudioController* AudioController::getInstance()
{
	return &m_this;
}

void AudioController::initilize()
{
	m_audioDevice = alcOpenDevice(nullptr);
	if (!m_audioDevice)
	{
		// Handle error
		ErrorLogger::logError("(AudioController) initilized failed to find a audio device");
	}

	m_audioContext = alcCreateContext(m_audioDevice, nullptr);
	if (!m_audioContext)
	{
		// Handle error
		ErrorLogger::logError("(AudioController) initilized failed to create an audio context");
	}

	if (!alcMakeContextCurrent(m_audioContext))
	{
		// Handle error
		ErrorLogger::logError("(AudioController) initilized failed to set audio context current");
	}

	alCall(alDistanceModel, AL_NONE);

	LPALGENEFFECTS alGenEffects = (LPALGENEFFECTS)alCallReturn(alGetProcAddress, "alGenEffects");
	LPALGENAUXILIARYEFFECTSLOTS alGenAuxiliaryEffectSlots = (LPALGENAUXILIARYEFFECTSLOTS)alCallReturn(alGetProcAddress, "alGenAuxiliaryEffectSlots");

	alCall(alGenAuxiliaryEffectSlots, 1, &m_effectSlot);
	alCall(alGenEffects, 1, &m_effect);
}

void AudioController::setMasterVolume(float value)
{
	m_mtx.lock();
	m_masterVolume = value;
	m_mtx.unlock();
}

float AudioController::getMasterVolume() const
{
	return m_masterVolume;
}

void AudioController::setMusicVolume(float value)
{
	m_mtx.lock();
	m_musicVolume = value;
	m_mtx.unlock();
}

float AudioController::getMusicVolume() const
{
	return m_musicVolume;
}

void AudioController::setEffectsVolume(float value)
{
	m_mtx.lock();
	m_effectsVolume = value;
	m_mtx.unlock();
}

float AudioController::getEffectsVolume() const
{
	return m_effectsVolume;
}

float3 AudioController::getListenerPosition() const
{
	float3 position;

	alCall(alGetListener3f, AL_POSITION, &position.x, &position.y, &position.z);
	position.z = -position.z;

	return position;
}

float3 AudioController::getListenerForward() const
{
	float orientation[6];
	float3 forward;

	alCall(alGetListenerfv, AL_ORIENTATION, orientation);
	forward.x = orientation[0];
	forward.y = orientation[1];
	forward.z = -orientation[2];

	return forward;
}

float3 AudioController::getListenerRigth() const
{
	float orientation[6];
	float3 forward, up, rigth;

	alCall(alGetListenerfv, AL_ORIENTATION, orientation);
	forward.x = orientation[0];
	forward.y = orientation[1];
	forward.z = -orientation[2];
	up.x = orientation[3];
	up.y = orientation[4];
	up.z = -orientation[5];

	up.Cross(forward, rigth);

	return rigth;
}

float3 AudioController::getListenerUp() const
{
	float orientation[6];
	float3 up;

	alCall(alGetListenerfv, AL_ORIENTATION, orientation);
	up.x = orientation[3];
	up.y = orientation[4];
	up.z = -orientation[5];

	return up;
}

void AudioController::update(double dt)
{
	m_mtx.lock();

	Camera& camera = Graphics::getInstance()->getActiveCamera();
	float3 position = camera.getPosition();
	float3 at = camera.getForward(), up = camera.getUp();

	// Update the listener
	alCall(alListener3f, AL_POSITION, position.x, position.y, -position.z);

	float data[6] = { at.x, at.y, -at.z, up.x, up.y, -up.z };
	alCall(alListenerfv, AL_ORIENTATION, data);

	Profiler::start("Clear playlist");
	// Delete sounds that have stopped playing
	ALenum state;
	for (unsigned int i = 0; i < m_playlist.size(); i++)
	{
		alCall(alGetSourcei, m_playlist[i].m_source, AL_SOURCE_STATE, &state);

		if (state == AL_STOPPED)
		{
			deleteSound(i);
			i--;
		}
	}
	Profiler::stop();

	Profiler::start("Calculate Environmental Sound");
	// Updates variables in the sounds based on the terrain 
	if (m_effectMixer != nullptr)
		m_effectMixer->update(dt, m_playlist);
	Profiler::stop();

	Profiler::start("Update Sounds");
	for (unsigned int i = 0; i < m_playlist.size(); i++)
	{
		state = m_playlist[i].getState();

		// Only update sounds that are actually playing
		if (state == AL_PLAYING)
		{
			// Reset the effects applied on the sound data from the previous frame
			m_playlist[i].clearModifiers(m_masterVolume, m_effectsVolume, m_musicVolume);

			if (m_playlist[i].m_data.effectsEnabled)
			{
				// Sets volume based on distance from the sound to the listener
				m_playlist[i].applyAttenuation(position);

				// Muffles the sound based on how much wall is between the sound
				// and the listener
				if (m_playlist[i].m_obstruction > 0.0f)
					m_playlist[i].applyMuffle(m_maxObstructionDistance);
			}

			m_playlist[i].updateFadeInOut(dt);

			// Update volume and pitch based on the result from attenuation, muffle, and fade.
			float gain = Map(m_playlist[i].m_instanceVolume, 0.0f, 1.0f, m_minGain, m_maxGain);
			alCall(alSourcef, m_playlist[i].m_source, AL_GAIN, gain);								// TODO: Make into some sort of function?
			alCall(alSourcef, m_playlist[i].m_source, AL_PITCH, m_playlist[i].m_instancePitch);		// TODO: Make into some sort of function?
		}
	}
	Profiler::stop();

#if DEV_MODE
	Profiler::start("Clearing debug playlist");
	for (unsigned int i = 0; i < m_deletedSounds.size(); i++)
	{
		if (m_deletedSounds[i].updateDeleteTimer(dt))
		{
			if (i != m_deletedSounds.size() - 1)
			{
				m_deletedSounds[i] = m_deletedSounds.back();
			}
			m_deletedSounds.pop_back();
		}
	}
	Profiler::stop();
#endif

	m_mtx.unlock();
}

void AudioController::flush()
{
	m_mtx.lock();

	while (!m_playlist.empty())
	{
		deleteSound(m_playlist.size() - 1);
	}

	m_mtx.unlock();
}

void AudioController::flush(SoundType type)
{
	m_mtx.lock();

	for (int i = 0; i < m_playlist.size(); i++)
	{
		if (m_playlist[i].m_data.type == type)
		{
			deleteSound(i);
			i--;
		}
	}

	m_mtx.unlock();
}

void AudioController::setEffectMixer(EffectMixer* effectMixer)
{
	m_mtx.lock();
	m_effectMixer = effectMixer;
	if (m_effectMixer != nullptr)
		m_effectMixer->init(m_audioDevice, m_effectSlot, m_effect);
	m_mtx.unlock();
}

void AudioController::quickPlay(std::string sound, float volume, float pitch)
{
	m_mtx.lock();

	std::shared_ptr<SoundID> id = std::make_shared<SoundID>(-1);
	ALuint buffer = m_audioFileManager.getSoundBuffer(sound);

	if (buffer != 0)
	{
		SoundData data;
		data.sound = sound;
		data.volume = volume;
		data.pitch = pitch;
		data.relative = true;
		data.effectsEnabled = false;
		
		*id = generateID();
		SoundInstance instance(data, buffer, id);

		///////////////////// Change or make function for setting position? /////////////////////
		alCall(alSourcei, instance.m_source, AL_SOURCE_RELATIVE, data.relative);
		alCall(alSourcef, instance.m_source, AL_MAX_GAIN, m_maxGain);
		alCall(alSourcef, instance.m_source, AL_MIN_GAIN, m_minGain);

		float instanceVolume = m_masterVolume * volume;
		if (instance.m_data.type == SoundType::Effect)
			instanceVolume *= m_effectsVolume;
		else
			instanceVolume *= m_musicVolume;

		float gain = Map(instanceVolume, 0.0f, 1.0f, m_minGain, m_maxGain);
		alCall(alSourcef, instance.m_source, AL_GAIN, gain);
		/////////////////////////////////////////////////////////////////////////////////////////

		m_playlist.push_back(instance);
		m_playlist.back().play();
	}

	m_mtx.unlock();
}

void AudioController::quickPlay3D(std::string sound, float3 position, float volume, float pitch)
{
	m_mtx.lock();

	std::shared_ptr<SoundID> id = std::make_shared<SoundID>(-1);
	ALuint buffer = m_audioFileManager.getSoundBuffer(sound);

	if (buffer != 0)
	{
		SoundData data;
		data.sound = sound;
		data.volume = volume;
		data.pitch = pitch;
		data.relative = false;
		data.effectsEnabled = true;

		*id = generateID();
		SoundInstance instance(data, buffer, id);
		
		///////////////////// Change or make function for setting position? /////////////////////
		alCall(alSourcei, instance.m_source, AL_SOURCE_RELATIVE, data.relative);
		alCall(alSource3f, instance.m_source, AL_POSITION, position.x, position.y, -position.z);
		alCall(alSourcef, instance.m_source, AL_MAX_GAIN, m_maxGain);
		alCall(alSourcef, instance.m_source, AL_MIN_GAIN, m_minGain);

		instance.clearModifiers(m_masterVolume, m_effectsVolume, m_musicVolume);
		instance.applyAttenuation(getListenerPosition());

		float gain = Map(instance.m_instanceVolume, 0.0f, 1.0f, m_minGain, m_maxGain);
		alCall(alSourcef, instance.m_source, AL_GAIN, gain);
		/////////////////////////////////////////////////////////////////////////////////////////

		m_playlist.push_back(instance);
		m_playlist.back().play();
	}

	m_mtx.unlock();
}

void AudioController::imGuiProperties(float dt)
{
	static SoundInstance::DebugPrintData imGuiDebugData;
	static std::string searchString;
	static bool showMusic = true, showEffect = true;

	std::vector<int> presentationOrderSounds;
	std::vector<int> presentationOrderDeleted;
	unsigned int index = 0;

	if (ImGui::TreeNode("Listener")) {
		float3 listenerPos = getListenerPosition();
		float3 listenerForward = getListenerForward();
		float3 listenerUp = getListenerUp();
		float3 listenerRigth = getListenerRigth();

		std::string listenerPosStr =     "Position: (" + std::to_string(listenerPos.x) + ", " + std::to_string(listenerPos.y) + ", " + std::to_string(listenerPos.z) + ")";
		std::string listenerForwardStr = "Forward:  (" + std::to_string(listenerForward.x) + ", " + std::to_string(listenerForward.y) + ", " + std::to_string(listenerForward.z) + ")";
		std::string listenerUpStr =	     "Up:       (" + std::to_string(listenerUp.x) + ", " + std::to_string(listenerUp.y) + ", " + std::to_string(listenerUp.z) + ")";
		std::string listenerRigthStr =   "Rigth:    (" + std::to_string(listenerRigth.x) + ", " + std::to_string(listenerRigth.y) + ", " + std::to_string(listenerRigth.z) + ")";

		ImGui::Text(listenerPosStr.c_str());
		ImGui::Text(listenerForwardStr.c_str());
		ImGui::Text(listenerUpStr.c_str());
		ImGui::Text(listenerRigthStr.c_str());

		ImGui::TreePop();
	}

	getPresentationOrder(m_playlist, presentationOrderSounds);
	getPresentationOrder(m_deletedSounds, presentationOrderDeleted);

	ImGui::Text("");
	ImGui::InputText("Search sound", &searchString);
	ImGui::Text("Sound type filters");
	ImGui::Checkbox("Show music", &showMusic);
	ImGui::SameLine();
	ImGui::Checkbox("Show SFX", &showEffect);

	
	ImGui::Text("                                                                        ");
	if (ImGui::TreeNode("Print values")) {
		ImGui::Checkbox("Show type", &imGuiDebugData.type.show);
		ImGui::Checkbox("Show source id", &imGuiDebugData.source.show);
		ImGui::Checkbox("Show index", &imGuiDebugData.id.show);
		ImGui::Checkbox("Show state", &imGuiDebugData.state.show);
		ImGui::Checkbox("Show looping", &imGuiDebugData.looping.show);
		ImGui::Checkbox("Show instance volume", &imGuiDebugData.instVolume.show);
		ImGui::Checkbox("Show instance pitch", &imGuiDebugData.instPitch.show);
		ImGui::Checkbox("Show distance", &imGuiDebugData.distance.show);
		ImGui::Checkbox("Show position", &imGuiDebugData.position.show);
		ImGui::Checkbox("Show relative", &imGuiDebugData.relative.show);
		ImGui::Checkbox("Show obstruction", &imGuiDebugData.obstruction.show);
		ImGui::Checkbox("Show effect", &imGuiDebugData.effect.show);
		ImGui::Checkbox("Show time", &imGuiDebugData.time.show);
		ImGui::TreePop();
	}

	ImGui::Text("");
	std::string numOfSounds = "Number of Live Sound Instances: " + std::to_string(m_playlist.size());
	ImGui::Text(numOfSounds.c_str());

	ImGui::BeginColumns("Sounds", 2);

	if (ImGui::Button("Flush all sounds"))
	{
		flush();
		presentationOrderSounds.clear();
	}

	if (ImGui::TreeNode("Live Sounds")) {

		for (unsigned int i = 0; i < presentationOrderSounds.size(); i++)
		{
			index = presentationOrderSounds[i];

			if ((showMusic  && m_playlist[index].m_data.type == SoundType::Music) || 
				(showEffect && m_playlist[index].m_data.type == SoundType::Effect))
			{
				if (m_playlist[index].m_data.sound.find(searchString) != std::string::npos)
				{
					if (m_playlist[index].printImGuiText(imGuiDebugData, false))
					{
						m_playlist[index].stop();
					}
				}
			}
		}

		ImGui::TreePop();
	}

	ImGui::NextColumn();

	if (ImGui::Button("Clear all deleted sounds"))
	{
		m_deletedSounds.clear();
		presentationOrderDeleted.clear();
	}

	if (ImGui::TreeNode("Deleted Sounds")) {

		for (unsigned int i = 0; i < presentationOrderDeleted.size(); i++)
		{
			index = presentationOrderDeleted[i];

			if ((showMusic  && m_deletedSounds[index].m_data.type == SoundType::Music) || 
				(showEffect && m_deletedSounds[index].m_data.type == SoundType::Effect))
			{
				if (m_deletedSounds[index].m_data.sound.find(searchString) != std::string::npos)
				{
					if (m_deletedSounds[index].printImGuiText(imGuiDebugData, true))
					{
						m_deletedSounds[index].m_debugDeleteTimer = 0.0f;
					}
				}
			}
		}

		ImGui::TreePop();
	}

}