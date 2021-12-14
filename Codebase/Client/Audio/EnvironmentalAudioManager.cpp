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

void EnvironmentalAudioManager::omitSamplers(std::vector<float>& distances, std::vector<line>& lines, std::vector<line>& omittedLines, float mean)
{
	for (unsigned int i = 0; i < lines.size(); i++)
	{
		if (distances[i] > 2 * mean)
		{
			omittedLines.push_back(lines[i]);
			lines.erase(lines.begin() + i);
			distances.erase(distances.begin() + i);
			i--;
		}
	}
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

	float3 startPos, endPos, intersectionNormal;
	float distance1 = 30, distance2 = 30;

	std::vector<float> distances, angles;
	std::vector<line> lines, omittedLines;

	// Raycast to get information from the enviorment
	for (size_t i = 0; i < m_samplingVectors.size(); i += 2)
	{
		m_mc->raycast(listenerPos, m_samplingVectors[i], distance1, startPos, intersectionNormal);
		angles.push_back(getAngle(-m_samplingVectors[i], intersectionNormal));

		m_mc->raycast(listenerPos, m_samplingVectors[i + 1], distance2, endPos, intersectionNormal);
		angles.push_back(getAngle(-m_samplingVectors[i + 1], intersectionNormal));

		lines.push_back(line());
		lines.back().startPoint = startPos;
		lines.back().endPoint = endPos;

		distances.push_back(distance1 + distance2);
		distance1 = 30;
		distance2 = 30;
	}

	// Do some calculations with the gathered data
	float meanReflectAngle = getMean(angles);
	float meanDistance = getMean(distances);
	float mad = getMeanAbsoluteDeviation(distances, meanDistance);	// MAD: Mean Absolute Deviation

	if (mad < meanDistance / m_thresholdDiv)
	{
		// We are in a room check if any sample vectors are outside the room, if yes, remove them
		m_lowMad = true;
		omitSamplers(distances, lines, omittedLines, meanDistance);

		if (omittedLines.size() != 0)
		{
			m_oldMeanDistance = meanDistance;
			m_oldMad = mad;

			// Recalculate the means since some sampeling vectors where remoevd
			meanDistance = getMean(distances);
			mad = getMeanAbsoluteDeviation(distances, meanDistance);
		}
	}
	else
		m_lowMad = false;

	float reflectionGain = 0.1f - Map(meanReflectAngle, 0.0f, DirectX::XM_PI, 0.0f, 0.1f);
	float decayTime = Map(meanDistance, 0.0f, 60.0f, 0.1f, 20.0f);

	setReverbVariable(decayTime, AL_REVERB_DECAY_TIME);
	if (!isnan(reflectionGain))
	{
		setReverbVariable(reflectionGain, AL_REVERB_REFLECTIONS_GAIN);
	}

	updateReverbEffect();

	// Capture data for ImGui and Debugging
	if (m_captureValues)
	{
		m_listenerPos = listenerPos;
		m_lines = lines;
		m_omittedLines = omittedLines;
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
	if (m_reverbUpdateTimer > m_updateTime)
	{
		updateReverb();
		m_reverbUpdateTimer -= m_updateTime;
	}
	Profiler::stop();

	for (unsigned int i = 0; i < m_lines.size(); i++)
		Graphics::getInstance()->debugDraw_line(m_lines[i].startPoint, m_lines[i].endPoint, float3(0.0f, 1.0f, 0.0f));
	for (unsigned int i = 0; i < m_omittedLines.size(); i++)
		Graphics::getInstance()->debugDraw_line(m_omittedLines[i].startPoint, m_omittedLines[i].endPoint, float3(1.0f, 0.0f, 0.0f));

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
	static float inputUpdateTime = m_updateTime;

	if (m_lowMad)
		ImGui::Text("Low MAD");
	else 
		ImGui::Text("High MAD");

	ImGui::Text("Mean Distance: %f, old Mean Distance: %f", m_meanDistance, m_oldMeanDistance);
	ImGui::Text("Mean Reflect Angle: %f", m_meanReflectAngle);
	ImGui::Text("Mean Absolute Deviation: %f, old Mad: %f", m_mad, m_oldMad);

	if (ImGui::InputFloat("Reverb update timer", &inputUpdateTime, 0.01f, 0.1f))
		m_updateTime = Clamp<float>(inputUpdateTime, 0.0f, 5.0f);

	if (ImGui::InputFloat("Low/High MAD Threshold divider", &inputThresholdDiv, 1.0f, 2.0f))
		m_thresholdDiv = Clamp<float>(inputThresholdDiv, 0.0f, 10.0f);

	if (ImGui::InputInt("Horizontal samples", &inputH, 1, 2))
		m_horizontalLines = Clamp<int>(inputH, 0, 10);
	if (ImGui::InputInt("Vertical samples", &inputV, 1, 2))
		m_verticalLines = Clamp<int>(inputV, 0, 10);

	if (ImGui::Button("Set sampeling size"))
		createSampelingSphere(m_horizontalLines, m_verticalLines);

	if (ImGui::Button("Draw sampeling lines"))
		m_captureValues = true;
}
