#pragma once
#include "MarchingCubeHandler.h"
#include "AudioController.h"

class EnvironmentalAudioManager : public EffectMixer
{
private:
	struct line
	{
		float3 startPoint;
		float3 endPoint;
	};

	std::shared_ptr<MarchingCubeHandler> m_mc;

	void updateObstruction(std::shared_ptr<SoundData> data);
	float getAngle(float3 vec1, float3 vec2);
	float getMeanAbsoluteDeviation(const std::vector<float>& data, float mean);
	float getMean(const std::vector<float>& data);
	void omitSamplers(std::vector<float>& distances, std::vector<line>& lines, std::vector<line>& omittedLines, float mean);
	void createSampelingSphere(unsigned int horizontalLines, unsigned int verticalLines);
	void updateReverb();

	bool m_lowMad = false;
	unsigned int m_horizontalLines = 4, m_verticalLines = 4;
	double m_reverbUpdateTimer = 0.0, m_updateTime = 0.25;
	std::vector<float3> m_samplingVectors;

	// Debug draw and ImGui
	float m_thresholdDiv = 3.0f;
	float m_oldMeanDistance = 0.0f, m_oldMad = 0.0f;
	float m_meanDistance = 0.0f, m_meanReflectAngle = 0.0f, m_mad = 0.0f;
	bool m_captureValues = false;
	float3 m_listenerPos;
	std::vector<line> m_lines;
	std::vector<line> m_omittedLines;

public:
	EnvironmentalAudioManager();
	~EnvironmentalAudioManager();

	void update(double dt, std::vector<std::shared_ptr<SoundData>>& playlist) override;

	void setTerrain(std::shared_ptr<MarchingCubeHandler> mc);
	void imgui_properties();
};

