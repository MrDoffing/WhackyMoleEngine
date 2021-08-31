#include "ErrorLogger.h"
#include <comdef.h>
#include <codecvt>

ErrorLogger ErrorLogger::m_this;

std::string ws2s(const std::wstring& wstr) {
	using convert_typeX = std::codecvt_utf8<wchar_t>;
	std::wstring_convert<convert_typeX, wchar_t> converterX;

	return converterX.to_bytes(wstr);
}

ErrorLogger::ErrorLogger() {
}

ErrorLogger::~ErrorLogger() { closeConsole(); }

void ErrorLogger::initilize()
{
	if (ERRORLOGGING_ENABLED) {
		AllocConsole();
		freopen_s(m_this.m_filePtr.get(), "CONOUT$", "w", stdout);
	}
}


void ErrorLogger::closeConsole() { 
	if (m_filePtr.get() != nullptr && ERRORLOGGING_ENABLED)
		fclose(*m_filePtr);
}

void ErrorLogger::messageBox(std::string message) {
	std::string errorMessage = "Error: " + message;
	MessageBoxA(NULL, errorMessage.c_str(), "Error", MB_ICONERROR);
}

void ErrorLogger::messageBox(HRESULT res, std::string message) {
	_com_error error(res);
	std::wstring convertedMessage = std::wstring(message.begin(), message.end());
	std::wstring errorMessage = L"Error: " + convertedMessage + L"\n" + error.ErrorMessage();
	MessageBoxW(NULL, errorMessage.c_str(), L"Error", MB_ICONERROR);
}

void ErrorLogger::messageBox(HRESULT res, std::wstring message) {
	_com_error error(res);
	std::wstring errorMessage = L"Error: " + message + L"\n" + error.ErrorMessage();
	MessageBoxW(NULL, errorMessage.c_str(), L"Error", MB_ICONERROR);
}

void ErrorLogger::logWarning(std::string message, HRESULT res) {
	if (ERRORLOGGING_ENABLED) {
		_com_error error(res);
		std::wstring resMessage = error.ErrorMessage();
		std::string output = message + " | " + ws2s(resMessage.c_str()) + "\n";

		HANDLE console = GetStdHandle(STD_OUTPUT_HANDLE);
		SetConsoleTextAttribute(console, 6); // 6 = Yellow
		std::cout << output << std::endl;
		SetConsoleTextAttribute(console, 15); // 15 = White
	}
}

void ErrorLogger::logWarning(std::string message) {
	if (ERRORLOGGING_ENABLED) {
		HANDLE console = GetStdHandle(STD_OUTPUT_HANDLE);
		SetConsoleTextAttribute(console, 6); // 6 = Yellow
		std::cout << message << std::endl;
		SetConsoleTextAttribute(console, 15); // 15 = White
	}
}

void ErrorLogger::logError(std::string message, HRESULT res) {
	if (ERRORLOGGING_ENABLED) {
		_com_error error(res);
		std::wstring resMessage = error.ErrorMessage();
		std::string output = message + " | " + ws2s(resMessage.c_str()) + "\n";

		HANDLE console = GetStdHandle(STD_OUTPUT_HANDLE);
		SetConsoleTextAttribute(console, 4); // 4 = Red
		std::cout << output << std::endl;
		SetConsoleTextAttribute(console, 15); // 15 = White
	}
}

void ErrorLogger::logError(std::string message) {
	if (ERRORLOGGING_ENABLED) {
		HANDLE console = GetStdHandle(STD_OUTPUT_HANDLE);
		SetConsoleTextAttribute(console, 4); // 4 = Red
		std::cout << message << std::endl;
		SetConsoleTextAttribute(console, 15); // 15 = White
	}
}

void ErrorLogger::log(std::string message) {
	if (ERRORLOGGING_ENABLED) {
		std::cout << message + "\n";
	}
}

void ErrorLogger::logFloat2(std::string description, float2 f2) {
	if (ERRORLOGGING_ENABLED) {
		std::cout << description + " : " + std::to_string(f2.x) + ", " + std::to_string(f2.y) + "\n";
	}
}

void ErrorLogger::logFloat3(std::string description, float3 f3) {
	if (ERRORLOGGING_ENABLED) {
		std::cout << description + " : " + std::to_string(f3.x) + ", " + std::to_string(f3.y) +
						 ", " + std::to_string(f3.z) + "\n";
	}
}

void ErrorLogger::logFloat4(std::string description, float4 f4) {
	if (ERRORLOGGING_ENABLED) {
		std::cout << description + " : " + std::to_string(f4.x) + ", " + std::to_string(f4.y) +
						 ", " + std::to_string(f4.z) + ", " + std::to_string(f4.w) + "\n";
	}
}

void ErrorLogger::logInt2(std::string description, XMINT2 i2) {
	if (ERRORLOGGING_ENABLED) {
		std::cout << description + " : " + std::to_string(i2.x) + ", " + std::to_string(i2.y) +
						 "\n";
	}
}
