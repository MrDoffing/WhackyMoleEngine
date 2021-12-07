#pragma once
#include "MarchingCubeHandler.h"
#include "AudioController.h"

class SoundOcclusion : public SoundOcclusionBase
{
private:
	std::shared_ptr<MarchingCubeHandler> m_mc;

	ALuint effectSlot = 0;
	ALuint effect = 0;

	void updateObstruction(std::shared_ptr<SoundData> data);
public:
	SoundOcclusion();
	~SoundOcclusion();

	void update(double dt, std::vector<std::shared_ptr<SoundData>>& playlist) override;
	void setTerrain(std::shared_ptr<MarchingCubeHandler> mc);
};

