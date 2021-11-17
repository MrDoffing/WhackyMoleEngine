#pragma once
#include "ds5w.h"

class DualSense 
{
private:
	// Context for controller
	DS5W::DeviceContext m_dsContext;

public:
	DualSense();
	~DualSense();

	void update();

};