#include "Graphics.h"

Graphics Graphics::m_this;

Graphics* Graphics::get()
{
	return &m_this;
}

D3DGame* Graphics::getD3DGame()
{
	return Graphics::get()->m_d3dGame;
}

ID3D11Device* Graphics::getDevice()
{
	return Graphics::get()->m_d3dGame->getDevice();
}

ID3D11DeviceContext* Graphics::getDeviceContext()
{
	return Graphics::get()->m_d3dGame->getDeviceContext();
}

void Graphics::initilize(D3DGame* d3dgame)
{
	m_d3dGame = d3dgame;

	m_commonStates = make_unique<CommonStates>(getDevice());
	m_bpostProcess = make_unique<BasicPostProcess>(getDevice());
}