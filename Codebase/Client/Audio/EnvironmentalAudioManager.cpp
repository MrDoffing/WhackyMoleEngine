#include "pch.h"
#include "EnvironmentalAudioManager.h"
#include "Graphics.h"
#include "Profiler.h"

void EnvironmentalAudioManager::updateObstruction(std::shared_ptr<SoundData> data)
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

float EnvironmentalAudioManager::getAngle(float3 vec1, float3 vec2)
{
	float numerator = vec1.Dot(vec2);
	float denominator = vec1.Length() * vec2.Length();

	if (denominator == 0.0f)
		0.001f;

	return acosf(Clamp<float>(numerator / denominator, -1.0f, 1.0f));
}

float EnvironmentalAudioManager::getMeanAbsoluteDeviation(const std::vector<float>& data, float mean)
{
	float mad = 0.0f;
	for (unsigned int i = 0; i < data.size(); i++)
		mad += fabsf(data[i] - mean);
	mad /= data.size();

	return mad;
}

float EnvironmentalAudioManager::getMean(const std::vector<float>& data)
{
	float mean = 0;
	for (unsigned int i = 0; i < data.size(); i++)
		mean += data[i];
	mean /= data.size();

	return mean;
}

void EnvironmentalAudioManager::createSampelingSphere(unsigned int horizontalLines, unsigned int verticalLines)
{
	m_samplingVectors.clear();
	std::vector<float3> samplingVectors;
	float3 position;
	
	horizontalLines++;
	verticalLines++;
	for (unsigned int i = 0; i < horizontalLines; i++)
	{
		for (unsigned int j = 0; j < verticalLines; j++)
		{
			position.x = sinf(DirectX::XM_PI * i / horizontalLines) * cosf(DirectX::XM_PI * j / verticalLines);
			position.y = cosf(DirectX::XM_PI * i / horizontalLines);
			position.z = sinf(DirectX::XM_PI * i / horizontalLines) * sinf(DirectX::XM_PI * j / verticalLines);

			samplingVectors.push_back(position);
		}
	}

	for (unsigned int i = 0; i < samplingVectors.size(); i++)
	{
		m_samplingVectors.push_back(samplingVectors[i]);
		m_samplingVectors.push_back(-samplingVectors[i]);
	}
}

void EnvironmentalAudioManager::updateReverb()
{
	float3 listenerPos = AudioController::getInstance()->getListenerPosition();

	float3 intersectionPos, intersectionNormal;
	float distance1 = 30, distance2 = 30;

	std::vector<float> distances, angles;
	std::vector<float3> intersectionPositions;

	for (unsigned int i = 0; i < m_samplingVectors.size(); i += 2)
	{
		m_mc->raycast(listenerPos, m_samplingVectors[i], distance1, intersectionPos, intersectionNormal);
		angles.push_back(getAngle(-m_samplingVectors[i], intersectionNormal));
		intersectionPositions.push_back(intersectionPos);

		m_mc->raycast(listenerPos, m_samplingVectors[i+1], distance2, intersectionPos, intersectionNormal);
		angles.push_back(getAngle(-m_samplingVectors[i+1], intersectionNormal));
		intersectionPositions.push_back(intersectionPos);

		distances.push_back(distance1 + distance2);
		distance1 = 30;
		distance2 = 30;
	}

	float meanReflectAngle = getMean(angles);
	float meanDistance = getMean(distances);
	float mad = getMeanAbsoluteDeviation(distances, meanDistance);

	if (mad < meanDistance / m_thresholdDiv)
	{
		m_lowMad = true;
		// Check for sampeling vectors to omit
	}
	else
	{
		m_lowMad = false;
		// Make sound less clear?
	}

	float decayTime = Map(meanDistance, 0.0f, 60.0f, 0.1f, 20.0f);
	setReverbVariable(decayTime);

	// Capture data for ImGui and Debugging
	if (m_captureValues)
	{
		m_listenerPos = listenerPos;
		m_intersecPositions = intersectionPositions;
		m_captureValues = false;
	}

	m_meanDistance = meanDistance;
	m_meanReflectAngle = meanReflectAngle;
	m_mad = mad;
}

EnvironmentalAudioManager::EnvironmentalAudioManager()
{
	AudioController::getInstance()->setEffectMixer(this);

	createSampelingSphere(m_horizontalLines, m_verticalLines);
}

EnvironmentalAudioManager::~EnvironmentalAudioManager()
{
	AudioController::getInstance()->setEffectMixer(nullptr);
}

void EnvironmentalAudioManager::update(double dt, std::vector<std::shared_ptr<SoundData>>& playlist)
{
	if (m_mc == nullptr)
		return;

	Profiler::start("Update dynamic reverb");
	m_reverbUpdateTimer += dt;
	if (m_reverbUpdateTimer > 0.25)
	{
		updateReverb();
		m_reverbUpdateTimer -= 0.25;
	}
	Profiler::stop();

	for (unsigned int i = 0; i < m_intersecPositions.size(); i++)
	{
		Graphics::getInstance()->debugDraw_line(m_listenerPos, m_intersecPositions[i], float3(0.0f, 1.0f, 0.0f));
	}

	Profiler::start("Update Obstruction");
	ALenum state;
	for (unsigned int i = 0; i < playlist.size(); i++)
	{
		alGetSourcei(playlist[i]->source, AL_SOURCE_STATE, &state);

		if (playlist[i]->effectsEnabled && (state == AL_PLAYING || playlist[i]->startPlaying))
		{
			updateObstruction(playlist[i]);
			setSoundOutput(playlist[i]->source, 0, 0);
		}
	}
	Profiler::stop();
}

void EnvironmentalAudioManager::setTerrain(std::shared_ptr<MarchingCubeHandler> mc)
{
	m_mc = mc;
}

void EnvironmentalAudioManager::imgui_properties()
{
	static int inputH = m_horizontalLines;
	static int inputV = m_verticalLines;
	static float inputThresholdDiv = m_thresholdDiv;

	if (m_lowMad)
	{
		ImGui::Text("Low MAD");
	}
	else 
	{
		ImGui::Text("High MAD");
	}

	ImGui::Text("Mean Distance: %f", m_meanDistance);
	ImGui::Text("Mean Reflect Angle: %f", m_meanReflectAngle);
	ImGui::Text("Mean Absolute Deviation: %f", m_mad);

	if (ImGui::InputFloat("Low/High MAD Threshold divider", &inputThresholdDiv, 1.0f, 2.0f))
	{
		m_thresholdDiv = Clamp<int>(inputThresholdDiv, 0.0f, 10.0f);
	}

	if (ImGui::InputInt("Horizontal samples", &inputH, 1, 2))
	{
		m_horizontalLines = Clamp<int>(inputH, 0, 10);
	}
	if (ImGui::InputInt("Vertical samples", &inputV, 1, 2))
	{
		m_verticalLines = Clamp<int>(inputV, 0, 10);
	}

	if (ImGui::Button("Set sampeling size"))
	{
		createSampelingSphere(m_horizontalLines, m_verticalLines);
	}

	if (ImGui::Button("Draw sampeling lines"))
	{
		m_captureValues = true;
	}
}
