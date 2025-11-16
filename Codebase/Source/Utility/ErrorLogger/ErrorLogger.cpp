#include "pch.h"
#include "ErrorLogger.h"
#include <string>
#include <ranges>

ErrorLogger ErrorLogger::m_this;

ErrorLogger::ErrorLogger() {}

ErrorLogger::~ErrorLogger()
{
	closeConsole();
}

void ErrorLogger::initilize()
{
#ifdef DEV_MODE
	AllocConsole();
	freopen_s(m_this.m_filePtr.get(), "CONOUT$", "w", stdout);
	m_this.m_isInitialized = true;
#endif
}

bool ErrorLogger::isInitialized()
{
	return m_this.m_isInitialized;
}


void ErrorLogger::closeConsole()
{
#ifdef DEV_MODE
	if (m_filePtr.get() != nullptr)
		fclose(*m_filePtr);
#endif
}

void ErrorLogger::logLocation(const std::source_location location)
{
	std::string fileName = location.file_name();
	// includes "C\user\...\actualFileName. Get last word
	fileName = fileName.substr(fileName.rfind('\\') + 1, fileName.size() - 1);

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
