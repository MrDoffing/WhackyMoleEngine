#include <iostream>
#include "ErrorLogger.h"
#include "Renderer.h"
#include "Input.h"
#include <Windows.h>
#include "VariableSyncer.h"
#include "Settings.h"
#include "StateStack.h"
#include "AudioController.h"
#include "SimpleDirectX.h"
#include "SteamAPICommunicator.h"
#include "Profiler.h"

#include <hidusage.h>
#ifndef HID_USAGE_PAGE_GENERIC
#define HID_USAGE_PAGE_GENERIC ((USHORT)0x01)
#endif
#ifndef HID_USAGE_GENERIC_MOUSE
#define HID_USAGE_GENERIC_MOUSE ((USHORT)0x02)
#endif

int CALLBACK WinMain(_In_ HINSTANCE appInstance, _In_opt_ HINSTANCE preInstance, _In_ LPSTR cmdLine,
	_In_ int cmdCount) {
	_CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);

	if (!SteamAPICommunicator::getInstance()->init())
		return 1; // failed initilizing SteamAPI

	Profiler::start("Init");

	Renderer::getInstance()->initalize(1280, 720);

	Timer timer;
	ErrorLogger errorLogger;
	Input* input = Input::getInstance();
	Input::initilize(Renderer::getInstance()->getHandle());

	Settings::initialize();
	ParticleSystem::ReadDescriptionList();
	MSG msg = { 0 };

	StateStack stateStack;
	stateStack.push(StateItem::State::MainState);

	Profiler::stop();

	// high definition mouse input
	RAWINPUTDEVICE Rid[1];
	Rid[0].usUsagePage = HID_USAGE_PAGE_GENERIC;
	Rid[0].usUsage = HID_USAGE_GENERIC_MOUSE;
	Rid[0].dwFlags = RIDEV_INPUTSINK;
	Rid[0].hwndTarget = Renderer::getInstance()->getHandle();
	RegisterRawInputDevices(Rid, 1, sizeof(Rid[0]));

	// random seed
	srand((unsigned int)time(NULL));

	timer.reset();

	while (stateStack.isEmpty() == false) {
		Profiler::start("Main Loop");
		timer.update();
		VariableSyncer::getInstance()->sync();
		input->update();
		AudioController::getInstance()->update();

		// start imgui frame
		ImGui_ImplDX11_NewFrame();
		ImGui_ImplWin32_NewFrame();
		ImGui::NewFrame();
		// Main loop
		Profiler::getInstance()->update(timer.getDt());
		Profiler::start("Update");
		stateStack.update(timer.getDt());
		Profiler::stop();
		input->event_frameReset(); // reset accumulation of input events
		Renderer::getInstance()->beginFrame();
		Profiler::start("Draw Setup");
		stateStack.draw();
		Profiler::stop();
		Profiler::start("Draw");
		Renderer::getInstance()->drawPipelineStates();
		Profiler::stop();
		stateStack.draw_hud();
		stateStack.handleRequest();
		Profiler::getInstance()->imgui_profile();

		// imgui assemble draw data
		ImGui::Render();
		// imgui Render Draw data
		ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

		Profiler::start("Render");
		Renderer::getInstance()->endFrame();
		Profiler::stop();

		SteamAPI_RunCallbacks();

		while (PeekMessage(&msg, 0, 0, 0, PM_REMOVE)) {
			TranslateMessage(&msg);
			DispatchMessage(&msg);
			switch (msg.message) {
			case WM_QUIT: {
				stateStack.pop((StateItem::State)-1, false); // pop all states
				break;
			}
			}
		}

		MSG msg = { 0 };

		Profiler::stop();
	}

	SteamAPICommunicator::getInstance()->shutdown();
	Settings::getInstance()->saveAllSetting();
	VariableSyncer::getInstance()->saveAll();
	return 0;
}