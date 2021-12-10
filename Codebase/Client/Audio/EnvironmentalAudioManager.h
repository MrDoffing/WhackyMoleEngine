#pragma once
#include "MarchingCubeHandler.h"
#include "AudioController.h"

class EnvironmentalAudioManager : public EffectMixer
{
private:
	/*struct line
	{
		float3 startPoint;
		float3 endPoint;
	};*/

	std::shared_ptr<MarchingCubeHandler> m_mc;

	void updateObstruction(std::shared_ptr<SoundData> data);
	float getAngle(float3 vec1, float3 vec2);
	void createSampelingSphere(unsigned int horizontalLines, unsigned int verticalLines);
	void updateReverb();

	double time = 0.0;
	std::vector<float3> m_samplingVectors;
	unsigned int m_sampleSubdiv = 2;
	std::vector<float> m_distances;
	std::vector<float3> m_intersecPos;
	float3 m_lastPlayerPos;

	// Debug draw
	float3 m_playerDrawPos;
	std::vector<float3> m_drawIntersecPos;
	//float dis[6] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};

public:
	EnvironmentalAudioManager();
	~EnvironmentalAudioManager();

	void update(double dt, std::vector<std::shared_ptr<SoundData>>& playlist) override;

	void setTerrain(std::shared_ptr<MarchingCubeHandler> mc);
	void imgui_properties();
};

