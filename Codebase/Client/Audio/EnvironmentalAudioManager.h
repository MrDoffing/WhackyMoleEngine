#pragma once
#include "MarchingCubeHandler.h"
#include "AudioController.h"

class EnvironmentalAudioManager : public EffectMixer
{
private:
	std::shared_ptr<MarchingCubeHandler> m_mc;

	void updateObstruction(std::shared_ptr<SoundData> data);

public:
	EnvironmentalAudioManager(std::shared_ptr<MarchingCubeHandler> mc);
	~EnvironmentalAudioManager();

	void update(double dt, std::vector<std::shared_ptr<SoundData>>& playlist) override;

	void setTerrain(std::shared_ptr<MarchingCubeHandler> mc);
};

