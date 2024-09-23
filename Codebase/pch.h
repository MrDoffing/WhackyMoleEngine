#pragma once

// This is the pch file, everything that does not get edited often goes here.
// Therefore most libraries will be put here, currently it is sorted in alphabetical order.

// Development mode, if true ImGui, ErrorLogger, TestingState and god mode will be enabled
#define DEV_MODE false

#define _SILENCE_ALL_CXX20_DEPRECATION_WARNINGS // Fixed errors produced after converting project to C++20

#include <atomic>
#include <Audio.h>
#include <chrono>
#include <codecvt>
#include <condition_variable>
#include <comdef.h>
#include <CommonStates.h>
#include <GamePad.h>
#include <chrono>
#include <deque>
#include <dwrite.h>
#include <dxgi1_6.h>
#include <fstream>
#include <functional>
#include <future>
#include <hidusage.h>
#include <iostream>
#include <iterator>
#include <list>
#include <array>
#include <string>
#include <Keyboard.h>
#include <limits>
#include <memory>
#include <Mouse.h>
#include <mutex>
#include <PostProcess.h>
#include <psapi.h>
#include <queue>
#include <stack>
#include <sstream>
#include <string>
#include <map>
#include <thread>
#include <time.h>
#include <vector>
#include <array>
#include <bitset>
#include <wincodec.h>
#include <Windows.h>
#include <windowsx.h>
#include <wrl.h>
#include <WRL/client.h>
#include <filesystem>

// dr_libs
#include "dr_wav.h"

// OpenAL
#include <AL/al.h>
#include <AL/alc.h>
#include <AL/alext.h>
#include <AL/alext.h>
#include <AL/efx.h>
#include <AL/efx-presets.h>

// FBX
#pragma warning( push )
#pragma warning( disable : 26495 )
#pragma warning( disable : 26451 )
#include <fbxsdk.h>
#pragma warning( pop )

//PhysX 
#pragma warning( push )
#pragma warning( disable : 26495 )
#pragma warning( disable : 26451 )
#pragma warning( disable : 33010 )
#include <PxPhysicsAPI.h>
#pragma warning( pop )

//D2D1
#include <d2d1.h>
#include <d2d1_1.h>
#include <d2d1_2.h>
#include <d2d1_3.h>
#include <d2d1helper.h>
#include <d2d1_1helper.h>
#include <d2d1_3helper.h>
#include <d2d1svg.h>
#include <dcommon.h>
#include <dwrite.h>
#include <dwrite_3.h>
#include <windowsx.h>

// Don't think we will need the effects so for now they are like this
//#include <d2d1effectauthor.h>
//#include <d2d1effectauthor_1.h>
//#include <d2d1effecthelpers.h>
//#include <d2d1effecthelpers.hlsli>
//#include <d2d1effects.h>
//#include <d2d1effects_1.h>
//#include <d2d1effects_2.h>
//#include <dcommon.h>


#include "_SimpleMath.h"
using DirectX::SimpleMath::Quaternion; // Rationale: Rotation is commonly used and this is too long to ref.
#include <WICTextureLoader.h>
#include <DirectXCollision.h>
#include "SimpleTypes.h"
/*
	_SimpleMath.h contains following files and libraries:
	#include "_DX11.h"

	#include <d3dcompiler.h>
	#include <d3d11.h>
	#include <SimpleMath.h>
*/

#include "_ImGui.h"
/*
	_ImGui.h contains following files:
	#include "imgui.h"
	#include "imgui_stdlib.h"
	#include "imgui_impl_dx11.h"
	#include "imgui_impl_win32.h"
	#include "implot.h"
	#include "implot_internal.h"
*/

#include "_Math.h"
/*
	_Math.h contains following libraries:
	#include <random>
*/

#include "ThreadPool.h"

#include "WStringConvertHelper.h"

template<typename CLASS>
class MutexProtected {
private:
	std::mutex m_mtx;
	CLASS m_data;
public:
	CLASS& lock() {
		m_mtx.lock();
		return m_data;
	}
	CLASS get() {
		m_mtx.lock();
		CLASS ret = m_data;
		m_mtx.unlock();
		return ret;
	}

	void unlock() { m_mtx.unlock(); }

	MutexProtected() {}
	MutexProtected(const CLASS& data) : m_data(data) {}
};

// Logging stuff
namespace Logger {
	static std::string filenameInPath(std::string filepath) {
		size_t idx = filepath.find_last_of("/\\");
		return filepath.substr(idx + 1);
	}
	/*
	* messageAttribute: 15 -> white, 6 -> yellow, 4 -> red
	*/
	static void PrintColoredMessage(std::string MACRO_FILE, int MACRO_LINE, std::string message, WORD messageAttribute) {
		HANDLE console = GetStdHandle(STD_OUTPUT_HANDLE);
		SetConsoleTextAttribute(console, messageAttribute); // 15->white, 6->yellow, 4->red
		std::cout << "(" << filenameInPath(MACRO_FILE) << ":" << MACRO_LINE << ") " << message << std::endl;
		SetConsoleTextAttribute(console, 15); // 15 = White
		__FILE__;
	}
	static void PrintColoredErrorCode(std::string MACRO_FILE, int MACRO_LINE, std::string message, int errorCode, WORD messageAttribute) {
		HANDLE console = GetStdHandle(STD_OUTPUT_HANDLE);
		SetConsoleTextAttribute(console, messageAttribute); // 15->white, 6->yellow, 4->red
		std::cout << "(" << filenameInPath(MACRO_FILE) << ":" << MACRO_LINE << " Error_Code " << int(errorCode) << ") " << message << std::endl;
		SetConsoleTextAttribute(console, 15); // 15 = White
	}
}

#define LOG_MESSAGE(message) Logger::PrintColoredMessage(__FILE__, __LINE__, message, 15);
#define LOG_MESSAGE_CODE(message, errorCode) Logger::PrintColoredErrorCode(__FILE__, __LINE__, message, errorCode, 15);

#define LOG_WARNING(message) Logger::PrintColoredMessage(__FILE__, __LINE__, message, 6);
#define LOG_WARNING_CODE(message, errorCode) Logger::PrintColoredErrorCode(__FILE__, __LINE__, message, errorCode, 6);

#define LOG_ERROR(message) Logger::PrintColoredMessage(__FILE__, __LINE__, message, 4);
#define LOG_ERROR_CODE(message, errorCode) Logger::PrintColoredErrorCode(__FILE__, __LINE__, message, errorCode, 4);
