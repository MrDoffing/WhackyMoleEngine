#pragma once
#include <fstream>
#include <string>
#include <vector>

template <typename VAR> static void fileWrite(std::ofstream& file, const VAR& variable) 
{
	file.write((char*)&variable, sizeof(VAR));
}

template <typename VAR> static void fileRead(std::ifstream& file, VAR& variable) 
{
	file.read((char*)&variable, sizeof(VAR));
}

template <typename VAR> static VAR fileRead(std::ifstream& file) 
{
	VAR ret;
	fileRead(file, ret);
	return ret;
}

static void fileWrite(std::ofstream& file, const std::string& str) 
{
	size_t length = str.length();
	fileWrite<size_t>(file, length);
	file.write(str.c_str(), length);
}

// Overwrite std::string
static void fileRead(std::ifstream& file, std::string& str) 
{
	size_t length = fileRead<size_t>(file);
	char* text = new char[length];
	file.read(text, length);
	str.clear();
	str.insert(0, text, length);
	delete[] text;
}
static std::string fileRead(std::ifstream& file)
{
	std::string ret;
	fileRead(file, ret);
	return ret;
}

// Overwrite std::vector
template <typename VAR> static void fileWrite(std::ofstream& file, const std::vector<VAR>& vector) 
{
	fileWrite<size_t>(file, vector.size());
	for (size_t i = 0; i < vector.size(); i++)
		fileWrite<VAR>(file, vector[i]);
}

template <typename VAR> static void fileRead(std::ifstream& file, std::vector<VAR>& vector) 
{
	size_t size = fileRead<size_t>(file);
	vector.resize(size);
	for (size_t i = 0; i < size; i++)
		fileRead<VAR>(file, vector[i]);
}