#include "pch.h"
#include "SoundOcclusion.h"

void SoundOcclusion::updateObstruction(std::shared_ptr<SoundData> data)
{
	float3 listenerPos, soundPos;
	listenerPos = AudioController::getInstance()->getListenerPosition();
	alGetSource3f(data->source, AL_POSITION, &soundPos.x, &soundPos.y, &soundPos.z);
	soundPos.z = -soundPos.z;

	ALint relative = 0;
	alGetSourcei(data->source, AL_SOURCE_RELATIVE, &relative);

	if (relative)
		soundPos += listenerPos;

	float obstruction = m_mc->measureWallThickness(listenerPos, soundPos);
	data->obstruction = obstruction;
}

SoundOcclusion::SoundOcclusion()
{
	alGenAuxiliaryEffectSlots = (LPALGENAUXILIARYEFFECTSLOTS)alGetProcAddress("alGenAuxiliaryEffectSlots");
	alDeleteAuxiliaryEffectSlots = (LPALDELETEAUXILIARYEFFECTSLOTS)alGetProcAddress("alDeleteAuxiliaryEffectSlots");
	alIsAuxiliaryEffectSlot = (LPALISAUXILIARYEFFECTSLOT)alGetProcAddress("alIsAuxiliaryEffectSlot");
	alAuxiliaryEffectSloti = (LPALAUXILIARYEFFECTSLOTI)alGetProcAddress("alAuxiliaryEffectSloti");

	alGenEffects = (LPALGENEFFECTS)alGetProcAddress("alGenEffects");
	alDeleteEffects = (LPALDELETEEFFECTS)alGetProcAddress("alDeleteEffects");
	alIsEffect = (LPALISEFFECT)alGetProcAddress("alIsEffect");
	alEffecti = (LPALEFFECTI)alGetProcAddress("alEffecti");
	alEffectf = (LPALEFFECTF)alGetProcAddress("alEffectf");

	alGenFilters = (LPALGENFILTERS)alGetProcAddress("alGenFilters");
	alDeleteFilters = (LPALDELETEFILTERS)alGetProcAddress("alGenFilters");
	alIsFilter = (LPALISFILTER)alGetProcAddress("alIsFilter");
	alFilteri = (LPALFILTERI)alGetProcAddress("alFilteri");
	alFilterf = (LPALFILTERF)alGetProcAddress("alFilterf");

	AudioController::getInstance()->setSoundOcclusion(this);

	alGenAuxiliaryEffectSlots(1, &m_effectSlot);
	alGenEffects(1, &m_effect);

	alGetError();
	alEffecti(m_effect, AL_EFFECT_TYPE, AL_EFFECT_REVERB);
	if (alGetError() != AL_NO_ERROR)
		ErrorLogger::logError("Reverb Effect not supported");

	alAuxiliaryEffectSloti(m_effectSlot, AL_EFFECTSLOT_EFFECT, m_effect);
	alGetError();
}

void SoundOcclusion::setReverbProperties()
{
	alEffectf(m_effect, AL_REVERB_DENSITY, m_values[0]);
	alEffectf(m_effect, AL_REVERB_DIFFUSION, m_values[1]);
	alEffectf(m_effect, AL_REVERB_GAIN, m_values[2]);
	alEffectf(m_effect, AL_REVERB_GAINHF, m_values[3]);
	alEffectf(m_effect, AL_REVERB_DECAY_TIME, m_values[4]);
	alEffectf(m_effect, AL_REVERB_DECAY_HFRATIO, m_values[5]);
	alEffectf(m_effect, AL_REVERB_REFLECTIONS_GAIN, m_values[6]);
	alEffectf(m_effect, AL_REVERB_REFLECTIONS_DELAY, m_values[7]);
	alEffectf(m_effect, AL_REVERB_LATE_REVERB_GAIN, m_values[8]);
	alEffectf(m_effect, AL_REVERB_LATE_REVERB_DELAY, m_values[9]);
	alEffectf(m_effect, AL_REVERB_AIR_ABSORPTION_GAINHF, m_values[10]);
	alEffectf(m_effect, AL_REVERB_ROOM_ROLLOFF_FACTOR, m_values[11]);
	alEffecti(m_effect, AL_REVERB_DECAY_HFLIMIT, m_DecayHFLimit);

	alAuxiliaryEffectSloti(m_effectSlot, AL_EFFECTSLOT_EFFECT, m_effect);
}

SoundOcclusion::~SoundOcclusion()
{
	AudioController::getInstance()->setSoundOcclusion(nullptr);
}

void SoundOcclusion::update(double dt, std::vector<std::shared_ptr<SoundData>>& playlist)
{
	if (m_mc == nullptr)
		return;

	ALenum state;
	for (unsigned int i = 0; i < playlist.size(); i++)
	{
		alGetSourcei(playlist[i]->source, AL_SOURCE_STATE, &state);

		if (playlist[i]->occluionActive && (state == AL_PLAYING || playlist[i]->startPlaying))
		{
			updateObstruction(playlist[i]);

			if (m_effetcsEnabled)
				alSource3i(playlist[i]->source, AL_AUXILIARY_SEND_FILTER, m_effectSlot, 0, AL_FILTER_NULL);
		}
	}
}

void SoundOcclusion::enableEffects(bool effects)
{
	m_effetcsEnabled = effects;
}

void SoundOcclusion::setTerrain(std::shared_ptr<MarchingCubeHandler> mc)
{
	m_mc = mc;
}

void SoundOcclusion::imgui_properties()
{
	for (int i = 0; i < 12; i++)
		ImGui::SliderFloat(m_varNames[i], &m_values[i], m_ranges[i][0], m_ranges[i][1]);
	ImGui::Checkbox(m_varNames[12], &m_DecayHFLimit);

	ImGui::PushStyleColor(ImGuiCol_Button, IM_COL32(50, 50, 150, 255));
	if (ImGui::Button("Set values", ImVec2(100, 25)))
		setReverbProperties();
	ImGui::PopStyleColor();
}
