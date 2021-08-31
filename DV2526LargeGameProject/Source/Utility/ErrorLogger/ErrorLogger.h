#pragma once
#include <Windows.h>
#include <iostream>
#include <memory>
#include <string>
#include "_SimpleMath.h"

using namespace std;

#define ERRORLOGGING_ENABLED true

class ErrorLogger {
public:
	static void initilize();
	static void messageBox(std::string message);
	static void messageBox(HRESULT res, std::wstring message);
	static void messageBox(HRESULT res, std::string message);
	static void logWarning(std::string message, HRESULT res);
	static void logWarning(std::string message);
	static void logError(std::string message, HRESULT res);
	static void logError(std::string message);
	static void log(std::string message);
	static void logFloat2(std::string description, float2 f2);
	static void logFloat3(std::string description, float3 f3);
	static void logFloat4(std::string description, float4 f4);
	static void logInt2(std::string description, XMINT2 i2);

private:
	static ErrorLogger m_this;
	std::unique_ptr<FILE*> m_filePtr = std::make_unique<FILE*>();
private:
	ErrorLogger();
	~ErrorLogger();

	void closeConsole();
};
