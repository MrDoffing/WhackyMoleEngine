#pragma once
#include "DualSense.h"
#include "JoyShock.h"

class GP
{
private:
	static GP m_this;

	ControllerType m_controllerType = ControllerType::NONE;

	// Xbox controller
	std::unique_ptr<DirectX::GamePad> m_gamePad;
	DirectX::GamePad::State m_gamePadState;
	DirectX::GamePad::ButtonStateTracker m_gamePadTracker;

	// DualSense (PS5) controller
	std::unique_ptr<DualSense> m_dualSenseController;

	// Switch/DS4 controller
	std::unique_ptr<JoyShock> m_joyShockController;

	float m_controllerSensitivity = 1.0f;

	float m_mouseUpdateInterval = 0.01f;
	float m_mouseUpdateCounter = 0.0f;

	bool m_digVibration = false;
	double m_digVibrationTimer = 0.0;
	bool m_mineralVibration = false;
	double m_mineralVibrationTimer = 0.0;
	bool m_bombVibration = false;
	double m_bombVibrationTimer = 0.0;
	bool m_bombFuseVibration = false;
	double m_bombFuseVibrationTimer = 0.0;
	bool m_landingVibration = false;
	double m_landingVibrationTimer = 0.0;
	bool m_grappleVibration = false;

	//Vibration settings
	float m_vibrationIntensity = 0.8f;
	float m_grappleLight = 0.12f;
	float m_grappleHeavy = 0.0f;
	float m_digLight = 0.48f;
	float m_digHeavy = 0.24f;
	float m_digDuration = 0.1f;
	float m_mineralHitLight = 1.0f;
	float m_mineralHitHeavy = 0.0f;
	float m_mineralHitDuration = 0.1f;
	float m_bombLight = 0.24f;
	float m_bombHeavy = 1.0f;
	float m_bombDuration = 0.5f;
	float m_bombFuseLight = 0.48f;
	float m_bombFuseHeavy = 0.0f;
	float m_bombFuseDuration = 0.1f;
	float m_landingLight = 0.24f;
	float m_landingHeavy = 0.0f;
	float m_landingDuration = 0.1f;

	int m_playerNumber = 0; // Use the first connected controller

	GP();
	void updateVibrations(double dt);

public:

	void initialize();
	void update(double dt);

	// Returns true once when gamePad is pressed
	bool gamePadPressed(GamePadButton button);
	// Returns true once when gamePad is released
	bool gamePadReleased(GamePadButton button);
	// Returns true continously while gamePad is pressed
	bool gamePadDown(GamePadButton button);
	// Returns true continously while gamePad is not pressed
	bool gamePadUp(GamePadButton button);

	// Returns left stick analog X value between -1.0f and 1.0f
	float leftStickX();
	// Returns left stick analog Y value between -1.0f and 1.0f
	float leftStickY();
	// Returns right stick analog X value between -1.0f and 1.0f
	float rightStickX();
	// Returns right stick analog Y value between -1.0f and 1.0f
	float rightStickY();

	void setVibrationIntensity(float value);
	float getVibrationIntensity();

	void setControllerSensitivity(float value);
	float getControllerSensitivity();

	void startDigVibration();
	void startMineralVibration();
	void startBombVibration(float distance);
	void startBombFuseVibration();
	void startLandingVibration();
	void startGrappleVibration();
	void stopGrappleVibration();

	void stopAllVibrations();

	void imgui_properties();

	// Checks if any gamePad button is pressed and returns the first one it finds
	GamePadButton checkGamePadPress();

	// Return controller type (Xbox, DS4, DS5, Joy-Con, Switch Pro or none)
	ControllerType getControllerType();

	static GP* getInstance();
};