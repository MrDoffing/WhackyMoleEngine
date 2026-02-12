#pragma once
#include <string>
#include <vector>
#include <locale>
#include <algorithm>
#include "ErrorLogger.h"

static std::wstring str2wstr(const std::string& s)
{
	if (s.empty())
		return std::wstring();
	return std::wstring(s.begin(), s.end());
}

// This method is locale-dependent. Handles empty strings and conversion errors.
static std::string wstr2str(const std::wstring& ws) {
	if (ws.empty())
		return std::string();

	size_t len = std::wcstombs(nullptr, ws.c_str(), 0);
	if (len == static_cast<size_t>(-1))
	{
		ErrorLogger::logWarning("wstr2str() wide-to-multibyte conversion failed.");
		return std::string();
	}
	if (len == 0)
		return std::string();

	std::vector<char> str(len + 1);		// +1 for null terminator
	std::wcstombs(str.data(), ws.c_str(), str.size());
	return std::string(str.data());
}

// Locale-independent string to lowercase (uses C locale to avoid Turkish locale issues)
static void toLowerInvariant(std::string& str) {
	std::locale loc("C");
	std::transform(str.begin(), str.end(), str.begin(), [&loc](char c) {
		return std::tolower(c, loc);
	});
}

// Locale-independent string to uppercase (uses C locale to avoid Turkish locale issues)
static void toUpperInvariant(std::string& str) {
	std::locale loc("C");
	std::transform(str.begin(), str.end(), str.begin(), [&loc](char c) {
		return std::toupper(c, loc);
	});
}

// Locale-independent wstring to lowercase (uses C locale to avoid Turkish locale issues)
static void toLowerInvariant(std::wstring& str) {
	std::locale loc("C");
	std::transform(str.begin(), str.end(), str.begin(), [&loc](wchar_t c) {
		return std::tolower(c, loc);
	});
}

// Locale-independent wstring to uppercase (uses C locale to avoid Turkish locale issues)
static void toUpperInvariant(std::wstring& str) {
	std::locale loc("C");
	std::transform(str.begin(), str.end(), str.begin(), [&loc](wchar_t c) {
		return std::toupper(c, loc);
	});
}


// This halted compilation
// according to cppreference, std::codecvt_utf8 is depricated in C++17, planned to be removed in C++26.
//static std::string wstr2str(const std::wstring ws) {
//	using convert_type = std::codecvt_utf8<wchar_t>;
//	static std::wstring_convert<convert_type, wchar_t> converter;
//	std::string convertedString = converter.to_bytes(ws);
//	return convertedString;
//}