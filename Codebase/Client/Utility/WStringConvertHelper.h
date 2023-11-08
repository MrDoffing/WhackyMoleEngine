#pragma once
#include <string>

static std::wstring str2wstr(const std::string& s)
{
	if (s == "")
		return std::wstring();
	return std::wstring(s.begin(), s.end());
}

static std::string wstr2str(const std::wstring ws) {
	using convert_type = std::codecvt_utf8<wchar_t>;
	static std::wstring_convert<convert_type, wchar_t> converter;
	std::string convertedString = converter.to_bytes(ws);
	return convertedString;
}