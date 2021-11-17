#include "pch.h"
#include "DualSense.h"

DualSense::DualSense()
{
	// Array of controller infos
	DS5W::DeviceEnumInfo infos[16];

	// Number of controllers found
	unsigned int controllersCount = 0;

	// Call enumerate function and switch on return value
	switch (DS5W::enumDevices(infos, 16, &controllersCount)) {
	case DS5W_OK:
		// The buffer was not big enough. Ignore for now
	case DS5W_E_INSUFFICIENT_BUFFER:
		break;

		// Any other error will terminate the application
	default:
		// Insert your error handling
		break;
	}

	// Check number of controllers
	if (!controllersCount) {
	}

	// Init controller and close application is failed
	if (DS5W_FAILED(DS5W::initDeviceContext(&infos[0], &m_dsContext))) {
	}
}

DualSense::~DualSense()
{
	DS5W::freeDeviceContext(&m_dsContext);
}

void DualSense::update()
{
	// Input state
	DS5W::DS5InputState inState;

	// Retrieve data
	if (DS5W_SUCCESS(DS5W::getDeviceInputState(&m_dsContext, &inState))) {
		// Check for the Logo button
		if (inState.buttonsB & DS5W_ISTATE_BTN_B_PLAYSTATION_LOGO) {
			// Break from while loop

		}

		// Create struct and zero it
		DS5W::DS5OutputState outState;
		ZeroMemory(&outState, sizeof(DS5W::DS5OutputState));

		// Set output data
		outState.leftRumble = inState.leftTrigger;
		outState.rightRumble = inState.rightTrigger;

		// Send output to the controller
		DS5W::setDeviceOutputState(&m_dsContext, &outState);
	}
}
