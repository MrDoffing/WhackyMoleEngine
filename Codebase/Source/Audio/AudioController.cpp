#include "pch.h"
#include "AudioController.h"
#include "ErrorLogger.h"
#include "Graphics.h"
#include "Profiler.h"
#include "AudioRepository.h"

AudioController AudioController::m_this;

std::shared_ptr<SoundID> AudioController::createSoundInstance(const SoundData& data)
{
	m_mtx.lock();

	std::shared_ptr<SoundID> id = std::make_shared<SoundID>(-1);
	Resource<AudioBuffer> bufferResource = AudioRepository::getInstance()->get(data.sound + ".wav", false);
	ALuint buffer = 0;
	if(bufferResource.isLoaded())
		buffer = bufferResource.get().getBuffer();

	if (buffer != 0)
	{
		*id = generateID();
		SoundInstance instance(data, buffer, id);
		instance.setPosition(data.position, data.relative);
		instance.setGainRange(m_minGain, m_maxGain);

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
	return (SoundID)m_playlist.size();
}

AudioController::AudioController()
{
	
}

AudioController::~AudioController()
{
	flush();
	
	LPALDELETEAUXILIARYEFFECTSLOTS alDeleteAuxiliaryEffectSlots = (LPALDELETEAUXILIARYEFFECTSLOTS)alGetProcAddress("alDeleteAuxiliaryEffectSlots");
	LPALAUXILIARYEFFECTSLOTI alAuxiliaryEffectSloti = (LPALAUXILIARYEFFECTSLOTI)alGetProcAddress("alAuxiliaryEffectSloti");
	LPALDELETEEFFECTS alDeleteEffects = (LPALDELETEEFFECTS)alGetProcAddress("alDeleteEffects");

	alAuxiliaryEffectSloti(m_effectSlot, AL_EFFECTSLOT_EFFECT, NULL);
	alDeleteEffects(1, &m_effect);
	alDeleteAuxiliaryEffectSlots(1, &m_effectSlot);

	m_audioDeviceManager.release();
}

AudioController* AudioController::getInstance()
{
	return &m_this;
}

void AudioController::initilize()
{
	// Check if audio initialization was successful
	if (!m_audioDeviceManager.initilize())
	{
		ErrorLogger::logWarning("(AudioController) Audio system initialization failed - audio will be disabled");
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

void AudioController::update(float dt)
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
	for (unsigned int i = 0; i < m_playlist.size(); i++)
	{
		if (m_playlist[i].removeSound())
		{
			deleteSound(i);
			i--;
		}
	}
	Profiler::stop();

	Profiler::start("Calculate Environmental Sound");
	// Updates variables in the sounds based on the terrain 
	if (m_effectMixer != nullptr)
	{
		m_effectMixer->update(dt);

		Profiler::start("Update Obstruction");
		for (unsigned int i = 0; i < m_playlist.size(); i++)
		{
			if (m_playlist[i].isEffectsEnabled())
			{
				m_effectMixer->updateEnviormentData(m_playlist[i]);
			}
		}
		Profiler::stop();
	}
	Profiler::stop();

	Profiler::start("Update Sounds");
	// Count how many instances of each sound are currently playing to prevent volume stacking
	std::unordered_map<std::string, int> soundInstanceCounts;
	for (unsigned int i = 0; i < m_playlist.size(); i++)
	{
		if (m_playlist[i].isActive())
		{
			std::string soundName = m_playlist[i].getSoundName();
			soundInstanceCounts[soundName]++;
		}
	}

	// Update each sound instance with its instance count
	for (unsigned int i = 0; i < m_playlist.size(); i++)
	{
		std::string soundName = m_playlist[i].getSoundName();
		int instanceCount = soundInstanceCounts[soundName];
		m_playlist[i].update(dt, position, m_masterVolume, m_effectsVolume, m_musicVolume, instanceCount);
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
		deleteSound((unsigned int)m_playlist.size() - 1);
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
		m_effectMixer->init(m_audioDeviceManager.getALCdevice(), m_effectSlot, m_effect);
	m_mtx.unlock();
}

void AudioController::quickPlay(std::string sound, float volume, float pitch)
{
	SoundData data;
	data.sound = sound;
	data.volume = volume;
	data.pitch = pitch;
	data.relative = true;
	data.effectsEnabled = false;
	data.cullingEnabled = false;
	data.cullingThreshold = 0.0f;

	std::shared_ptr <SoundID> id = createSoundInstance(data);

	m_mtx.lock();
	int index = *id;
	if (index >= 0)
	{
		m_playlist[index].play();
	}
	m_mtx.unlock();
}

void AudioController::quickPlay3D(std::string sound, float3 position, float volume, float pitch, float cullingThreshold)
{
	SoundData data;
	data.sound = sound;
	data.position = position;
	data.volume = volume;
	data.pitch = pitch;
	data.relative = false;
	data.effectsEnabled = true;
	data.cullingEnabled = true;
	data.cullingThreshold = cullingThreshold;

	std::shared_ptr<SoundID> id = createSoundInstance(data);

	m_mtx.lock();
	int index = *id;
	if (index >= 0)
	{
		m_playlist[index].play();
	}
	m_mtx.unlock();
}



void AudioController::setAudioDevice(const std::string& deviceName)
{
	m_audioDeviceManager.setDevice(deviceName);
}

std::vector<std::string> AudioController::getAvailableDevices() const
{
	return m_audioDeviceManager.getAvailableDevices();
}



void AudioController::imGuiProperties(float dt)
{
	m_mtx.lock();

	static SoundInstance::DebugPrintData imGuiDebugData;
	static std::string searchString;
	static bool showMusic = true, showEffect = true;

	std::vector<int> presentationOrderSounds;
	std::vector<int> presentationOrderDeleted;
	unsigned int index = 0;

	m_audioDeviceManager.ImGuiProperties();
	ImGui::Text("");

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
		ImGui::Checkbox("Show if culled", &imGuiDebugData.culled.show);
		ImGui::TreePop();
	}

	ImGui::Text("");
	std::string numOfSounds = "Number of Live Sound Instances: " + std::to_string(m_playlist.size());
	ImGui::Text(numOfSounds.c_str());

	ImGui::BeginColumns("Sounds", 2);

	if (ImGui::Button("Flush all sounds"))
	{
		m_mtx.unlock();
		flush();
		m_mtx.lock();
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

	if (ImGui::TreeNode("Deleted Sounds")) 
	{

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

	m_mtx.unlock();
}