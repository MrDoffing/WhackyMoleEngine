#include "pch.h"
#include "GlobalCBuffer.h"

void GlobalCBuffer::updateBuffer()
{
	m_cb.updateBuffer();
}

GlobalCBuffer::GlobalCBuffer()
{
	m_cb.init();

	m_cb.time = 0.f;

	m_cb.bindVS(13); // bind to last cbuffer slot
	m_cb.bindGS(13); // bind to last cbuffer slot
	m_cb.bindPS(13); // bind to last cbuffer slot
}

void GlobalCBuffer::setTime(float time)
{
	m_cb.time = time;
}

void GlobalCBuffer::update(double dt)
{
	m_cb.time += (float)dt;
	updateBuffer();
}

float4& GlobalCBuffer::getTest()
{
	return m_cb.test;
}

void GlobalCBuffer::displayImGuiSettings()
{
	float cb_testArr[4] = { m_cb.test.x,m_cb.test.y,m_cb.test.z,m_cb.test.w };
	static float minVal[4] = { 0.f };
	static float maxVal[4] = { 10.f, 3.f, 3.f, 1 };
	std::string strArr[4] = { "x", "y", "z", "w" };
	static bool showSettings = false;

	if (ImGui::TreeNode("Global buffers"))
	{
		ImGui::PushItemWidth(150);

		for (int i = 0; i < 4; i++)
		{
			float speed = (maxVal[i] - minVal[i]) / 200.f;
			ImGui::DragFloat(("test_" + strArr[i]).c_str(), &cb_testArr[i], speed, minVal[i], maxVal[i]);
			if (showSettings)
			{
				ImGui::SameLine();
				if (ImGui::DragFloat(("min" + strArr[i]).c_str(), &minVal[i]))
				{
					minVal[i] = min(minVal[i], maxVal[i]);
				}
				ImGui::SameLine();
				if (ImGui::DragFloat(("max" + strArr[i]).c_str(), &maxVal[i]))
				{
					maxVal[i] = max(minVal[i], maxVal[i]);
				}
			}

		}
		ImGui::Checkbox("Show settings", &showSettings);
		static bool showMaterials = true;
		if (ImGui::Checkbox("Show pretty materials", &showMaterials))
		{
			if (showMaterials)
			{
				cb_testArr[3] = 1.f;
			}
			else
			{
				cb_testArr[3] = 0.f;
			}
		}
		m_cb.test = float4(cb_testArr[0], cb_testArr[1], cb_testArr[2], cb_testArr[3]);
		ImGui::PopItemWidth();
		ImGui::TreePop();
	}
}
