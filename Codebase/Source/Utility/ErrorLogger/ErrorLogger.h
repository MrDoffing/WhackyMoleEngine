#pragma once
#include <cstdio>
#include <memory>
#include <mutex>
#include <source_location>
#include <string>
#include <vector>

class ErrorLogger 
{

public:
	static void initialize();
	static bool isInitialized();
	static void messageBox(std::string message);
	static void messageBox(HRESULT res, std::wstring message);
	static void messageBox(HRESULT res, std::string message);
	static void logWarning(std::string message, HRESULT res, const std::source_location loc = std::source_location::current());
	static void logWarning(std::string message, const std::source_location loc = std::source_location::current());
	static void logError(std::string message, HRESULT res, const std::source_location loc = std::source_location::current());
	static void logError(std::string message, const std::source_location loc = std::source_location::current());
	static void log(std::string message);
	static void logFloat2(std::string description, float2 f2);
	static void logFloat3(std::string description, float3 f3);
	static void logFloat4(std::string description, float4 f4);
	static void logInt2(std::string description, DirectX::XMINT2 i2);
	
	// Get accumulated error messages for Steam Breakpad (64-bit compatible)
	static std::string getAccumulatedErrorsForSteam();

private:
	static ErrorLogger m_this;
	struct FileCloser { void operator()(FILE* p) const { if (p) fclose(p); } };
	std::unique_ptr<FILE, FileCloser> m_filePtr;
	bool m_isInitialized = false;
	
	// Thread-safe error accumulation for Steam reporting (64-bit Breakpad)
	static std::mutex m_steamErrorsMutex;
	static std::vector<std::string> m_steamErrors;
	static std::string m_steamComment; // Persistent storage for Steam minidump comment
	static const size_t MAX_STEAM_ERRORS = 10; // Keep last 10 errors
	
private:
	ErrorLogger();
	~ErrorLogger();

	void closeConsole();
	static void logLocation(const std::source_location loc);
	static void reportToSteam(const std::string& message, const std::source_location& loc);
};
