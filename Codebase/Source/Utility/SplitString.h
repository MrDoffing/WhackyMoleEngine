#include <string>
#include <vector>


std::vector<std::wstring> splitWString(const std::wstring& str, wchar_t delimiter) {
	std::vector<std::wstring> result;
	size_t start = 0;
	size_t end;

	while ((end = str.find(delimiter, start)) != std::wstring::npos) {
		result.push_back(str.substr(start, end - start));
		start = end + 1;
	}

	result.push_back(str.substr(start));

	return result;
}

std::vector<std::string> splitString(const std::string& str, char delimiter) {
	std::vector<std::string> result;
	size_t start = 0;
	size_t end;

	while ((end = str.find(delimiter, start)) != std::string::npos) {
		result.push_back(str.substr(start, end - start));
		start = end + 1;
	}

	result.push_back(str.substr(start));

	return result;
}