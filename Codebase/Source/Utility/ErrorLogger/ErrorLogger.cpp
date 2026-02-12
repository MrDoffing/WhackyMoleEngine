#include "pch.h"
#include "ErrorLogger.h"
#include <string>
#include <ranges>
#include <sstream>
#include <algorithm>
#ifdef USE_BREAKPAD_HANDLER
#include <steam_api.h>
#endif

ErrorLogger ErrorLogger::m_this;
std::mutex ErrorLogger::m_steamErrorsMutex;
std::vector<std::string> ErrorLogger::m_steamErrors;
std::string ErrorLogger::m_steamComment;

ErrorLogger::ErrorLogger() {}

ErrorLogger::~ErrorLogger()
{
	closeConsole();
}

void ErrorLogger::initialize()
{
#ifdef DEV_MODE
	AllocConsole();
	FILE* fp = nullptr;
	if (freopen_s(&fp, "CONOUT$", "w", stdout) == 0 && fp != nullptr)
	{
		m_this.m_filePtr.reset(fp);
		m_this.m_isInitialized = true;
	}
#endif
}

bool ErrorLogger::isInitialized()
{
	return m_this.m_isInitialized;
}

void ErrorLogger::closeConsole()
{
#ifdef DEV_MODE
	m_filePtr.reset();
#endif
}

void ErrorLogger::logLocation(const std::source_location location)
{
	std::string fileName = location.file_name();
	// Extract filename from path (handles both \ and /)
	size_t lastSlash = fileName.find_last_of("\\/");
	if (lastSlash != std::string::npos)
		fileName = fileName.substr(lastSlash + 1);

	std::cout << "file: "
		<< fileName << '('
		<< location.line() << ':'
		<< location.column() << ") `"
		<< location.function_name() << "`: ";
}

void ErrorLogger::messageBox(std::string message)
{
	std::string errorMessage = "Error: " + message;
	MessageBoxA(NULL, errorMessage.c_str(), "Error", MB_ICONERROR);
}

void ErrorLogger::messageBox(HRESULT res, std::string message)
{
	_com_error error(res);
	std::wstring convertedMessage = std::wstring(message.begin(), message.end());
	std::wstring errorMessage = L"Error: " + convertedMessage + L"\n" + error.ErrorMessage();
	MessageBoxW(NULL, errorMessage.c_str(), L"Error", MB_ICONERROR);
}

void ErrorLogger::messageBox(HRESULT res, std::wstring message)
{
	_com_error error(res);
	std::wstring errorMessage = L"Error: " + message + L"\n" + error.ErrorMessage();
	MessageBoxW(NULL, errorMessage.c_str(), L"Error", MB_ICONERROR);
}

void ErrorLogger::logWarning(std::string message, HRESULT res, const std::source_location loc)
{
#ifdef DEV_MODE
	if (!isInitialized())
		return;

	_com_error error(res);
	std::wstring resMessage = error.ErrorMessage();
	std::string output = message + " | " + wstr2str(resMessage.c_str()) + "\n";

	HANDLE console = GetStdHandle(STD_OUTPUT_HANDLE);
	SetConsoleTextAttribute(console, 6); // 6 = Yellow
	logLocation(loc);
	std::cout << output << std::endl;
	SetConsoleTextAttribute(console, 15); // 15 = White
#endif
}

void ErrorLogger::logWarning(std::string message, const std::source_location loc)
{
#ifdef DEV_MODE
	if (!isInitialized())
		return;

	HANDLE console = GetStdHandle(STD_OUTPUT_HANDLE);
	SetConsoleTextAttribute(console, 6); // 6 = Yellow
	logLocation(loc);
	std::cout << message << std::endl;
	SetConsoleTextAttribute(console, 15); // 15 = White
#endif
}

void ErrorLogger::logError(std::string message, HRESULT res, const std::source_location loc)
{
#ifdef DEV_MODE
	if (!isInitialized())
		return;

	_com_error error(res);
	std::wstring resMessage = error.ErrorMessage();
	std::string output = message + " | " + wstr2str(resMessage.c_str()) + "\n";

	HANDLE console = GetStdHandle(STD_OUTPUT_HANDLE);
	SetConsoleTextAttribute(console, 4); // 4 = Red
	logLocation(loc);
	std::cout << output << std::endl;
	SetConsoleTextAttribute(console, 15); // 15 = White
#else
	// Report to Steam when not in DEV_MODE
	reportToSteam(message + " | HRESULT: " + std::to_string(res), loc);
#endif
}

void ErrorLogger::logError(std::string message, const std::source_location loc)
{
#ifdef DEV_MODE
	if (!isInitialized())
		return;

	HANDLE console = GetStdHandle(STD_OUTPUT_HANDLE);
	SetConsoleTextAttribute(console, 4); // 4 = Red
	logLocation(loc);
	std::cout << message << std::endl;
	SetConsoleTextAttribute(console, 15); // 15 = White
#else
	// Report to Steam when not in DEV_MODE
	reportToSteam(message, loc);
#endif
}

void ErrorLogger::log(std::string message)
{
#ifdef DEV_MODE
	if (!isInitialized())
		return;

	std::cout << message + "\n";
#endif
}

void ErrorLogger::logFloat2(std::string description, float2 f2)
{
#ifdef DEV_MODE
	if (!isInitialized())
		return;

	std::cout << description + " : " + std::to_string(f2.x) + ", " + std::to_string(f2.y) + "\n";
#endif
}

void ErrorLogger::logFloat3(std::string description, float3 f3)
{
#ifdef DEV_MODE
	if (!isInitialized())
		return;

	std::cout << description + " : " + std::to_string(f3.x) + ", " + std::to_string(f3.y) +
		", " + std::to_string(f3.z) + "\n";
#endif
}

void ErrorLogger::logFloat4(std::string description, float4 f4)
{
#ifdef DEV_MODE
	if (!isInitialized())
		return;

	std::cout << description + " : " + std::to_string(f4.x) + ", " + std::to_string(f4.y) +
		", " + std::to_string(f4.z) + ", " + std::to_string(f4.w) + "\n";
#endif
}

void ErrorLogger::logInt2(std::string description, DirectX::XMINT2 i2)
{
#ifdef DEV_MODE
	if (!isInitialized())
		return;

	std::cout << description + " : " + std::to_string(i2.x) + ", " + std::to_string(i2.y) + "\n";
#endif
}

void ErrorLogger::reportToSteam(const std::string& message, const std::source_location& loc)
{
#ifdef USE_BREAKPAD_HANDLER
	// Check if Steam API is available (SteamAPI_Init returns true if already initialized)
	if (!SteamAPI_Init() || !SteamUtils())
		return; // Steam not available

	// Build error message with location info
	std::stringstream errorMsg;
	std::string fileName = loc.file_name();
	// Extract just the filename from the full path
	size_t lastSlash = fileName.find_last_of("\\/");
	if (lastSlash != std::string::npos)
	{
		fileName = fileName.substr(lastSlash + 1);
	}

	errorMsg << "Error: " << message
		<< " | File: " << fileName
		<< " | Line: " << loc.line()
		<< " | Function: " << loc.function_name();

	// Accumulate error for inclusion in crash dumps (64-bit Breakpad compatible)
	{
		std::lock_guard<std::mutex> lock(m_steamErrorsMutex);
		m_steamErrors.push_back(errorMsg.str());
		// Keep only the most recent errors (oldest first)
		if (m_steamErrors.size() > MAX_STEAM_ERRORS)
		{
			m_steamErrors.erase(m_steamErrors.begin());
		}
	}

	// Update Steam minidump comment with accumulated errors
	// This will be included in the next crash dump (works with 64-bit Breakpad)
	// Use static storage to ensure the string pointer remains valid for Steam API
	m_steamComment = getAccumulatedErrorsForSteam();
	SteamAPI_SetMiniDumpComment(m_steamComment.c_str());
#endif
}

std::string ErrorLogger::getAccumulatedErrorsForSteam()
{
	std::lock_guard<std::mutex> lock(m_steamErrorsMutex);

	if (m_steamErrors.empty())
	{
		return "MineralMadness | No errors logged";
	}

	std::stringstream result;
	result << "MineralMadness | Recent errors (" << m_steamErrors.size() << "):\n";
	for (size_t i = 0; i < m_steamErrors.size(); ++i)
	{
		result << "[" << (i + 1) << "] " << m_steamErrors[i];
		if (i < m_steamErrors.size() - 1)
		{
			result << "\n";
		}
	}

	return result.str();
}
