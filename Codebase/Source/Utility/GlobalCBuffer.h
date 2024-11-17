#pragma once
#include <SimpleDirectX.h>
// purpose of the buffer is to have global variables is shaders. 
// for now I can only think of time, but though this might be usefull going forward

struct GlobalCBufferData
{
	float time = 0;
	float3 padding = float3(0.f);
	float4 test = float4(1.f);		// Easy prototyping with ImGui in Scene->showGlobalBuffer
	GlobalCBufferData()
	{
		// temp values goes here:
	}
};

class GlobalCBuffer
{
private:

	ConstantBuffer<GlobalCBufferData> m_cb;
	void updateBuffer();
public:
	GlobalCBuffer();
	void setTime(float time);
	void update(double dt);
	float4& getTest();
	void displayImGuiSettings();
};

