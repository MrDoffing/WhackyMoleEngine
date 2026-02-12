#pragma once
#include <iostream>
#include <fstream>
#include <algorithm>
#include <Windows.h>
#include <sys/stat.h>
#include <vector>
#include <string>
#include "WStringConvertHelper.h"

namespace SimpleFilesystem
{

	static bool getFileDesc(std::string path, struct stat& desc)
	{
		if (stat(path.c_str(), &desc) != 0)
		{
			// error
			return false;
		}
		return true;
	}

	static std::vector<std::string> splitPath(std::string path)
	{
		std::vector<std::string> sections;
		sections.push_back("");
		for (size_t i = 0; i < path.length(); i++)
		{
			if (path[i] == '/')
			{
				sections.push_back("");
			}
			else
			{
				sections.back() += path[i];
			}
		}
		return sections;
	}

	static bool fileExists(std::string path)
	{
		std::fstream file;
		file.open(path);
		if (file.is_open())
		{
			file.close();
			return true;
		}
		return false;
	}

	static void readDirectory(const std::string& name, std::vector<std::string>& v)
	{
		v.clear();
		std::string pattern(name);
		pattern.append("\\*");
		WIN32_FIND_DATA data;
		HANDLE hFind;
		if ((hFind = FindFirstFile(str2wstr(pattern).c_str(), &data)) != INVALID_HANDLE_VALUE)
		{
			do {
				std::wstring ws(data.cFileName);
				std::string str;
				std::transform(ws.begin(), ws.end(), std::back_inserter(str), [](wchar_t c) { return static_cast<char>(c); });
				
				v.push_back(str);
			} while (FindNextFile(hFind, &data) != 0);
			FindClose(hFind);
		}
		// Remove "." and ".." entries (order may vary)
		v.erase(std::remove(v.begin(), v.end(), "."), v.end());
		v.erase(std::remove(v.begin(), v.end(), ".."), v.end());
	}

	static void createDirectory(std::string path)
	{
		CreateDirectory(str2wstr(path).c_str(), NULL);
	}

	static void filterByEnding(std::vector<std::string>& paths, std::string fileEnding)
	{
		for (size_t i = 0; i < paths.size(); i++)
		{
			bool del = true;
			size_t offset = paths[i].find('.', 0);
			if (offset != std::string::npos)
			{
				offset++; // skip '.'
				std::string strEnd = paths[i].substr(offset, paths[i].length() - offset);
				if (strEnd == fileEnding)
					del = false;
			}
			if (del)
			{
				paths.erase(paths.begin() + i);
				i--;
			}
		}
	}

	static std::string cutEnding(std::string path)
	{
		size_t offset = path.find('.', 0);
		if (offset != std::string::npos)
		{
			return path.substr(0, offset);
		}
		return path;
	}

	static void cutEnding(std::vector<std::string>& paths)
	{
		for (size_t i = 0; i < paths.size(); i++)
			paths[i] = cutEnding(paths[i]);
	}

	static bool copyFile(std::string sourcePath, std::string destinationPath) {
		char buf[BUFSIZ];
		size_t size;

		FILE* source = fopen(sourcePath.c_str(), "rb");
		FILE* dest = fopen(destinationPath.c_str(), "wb");

		if (source == nullptr || dest == nullptr)
			return false; // failed

		while ((size = fread(buf, 1, BUFSIZ, source)) > 0)
		{
			if (fwrite(buf, 1, size, dest) != size)
			{
				fclose(source);
				fclose(dest);
				return false;
			}
		}

		bool success = (ferror(source) == 0);
		fclose(source);
		fclose(dest);

		return success;
	}

}