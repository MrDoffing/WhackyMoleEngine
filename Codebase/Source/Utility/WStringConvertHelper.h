#pragma once
#include <string>
#include <vector>
#include "ErrorLogger.h"

static std::wstring str2wstr(const std::string& s)
{
	if (s == "")
		return std::wstring();
	return std::wstring(s.begin(), s.end());
}

// this method is locale dependant. I don't know how that affects us.
static std::string wstr2str(const std::wstring& ws) {
	size_t len = std::wcstombs(nullptr, ws.c_str(), 0);		// call with nullptr as destination to fetch length needed
	if (len == 0)
		ErrorLogger::logWarning("wstr2str() called with empty string.");
	std::vector<char> str(len + 1);		// +1 for nullTerminator
	std::wcstombs(str.data(), ws.c_str(), str.size());
	return std::string(str.data());
}


// This halted compilation
// according to cppreference, std::codecvt_utf8 is depricated in C++17, planned to be removed in C++26.
//static std::string wstr2str(const std::wstring ws) {
//	using convert_type = std::codecvt_utf8<wchar_t>;
//	static std::wstring_convert<convert_type, wchar_t> converter;
//	std::string convertedString = converter.to_bytes(ws);
//	return convertedString;
//}