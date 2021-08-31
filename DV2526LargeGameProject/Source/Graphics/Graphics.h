#pragma once
#include "D3DGame.h"
#include <CommonStates.h>
#include <PostProcess.h>

class Graphics
{
private:
	// --- PRIVATE VARIABLES
	static Graphics m_this;
	D3DGame* m_d3dGame = nullptr;
	
	unique_ptr<CommonStates> m_commonStates;
	unique_ptr<BasicPostProcess> m_bpostProcess;
private:
	// --- PRIVATE FUNCTIONS ---

	Graphics();

public:
	// --- PUBLIC FUNCTIONS
	static Graphics* get();
	static D3DGame* getD3DGame();
	static ID3D11Device* getDevice();
	static ID3D11DeviceContext* getDeviceContext();

	void initilize(D3DGame* d3dgame);
};

