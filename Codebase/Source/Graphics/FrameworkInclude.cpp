#include "pch.h"
#include "FrameworkInclude.h"

#include "filesystemHelper.h"
#include "ErrorLogger.h"

void FrameworkInclude::pushDirectory(std::string path)
{
	// Note: Should append even if path is an empty string!
	m_directoryQueue.push_back(path);
}

void FrameworkInclude::popDirectory()
{
	m_directoryQueue.pop_back();
}

std::string FrameworkInclude::getDirectoryQueuePath() const
{
	std::string dirPath;
	for (size_t i = 0; i < m_directoryQueue.size(); i++)
		dirPath += m_directoryQueue[i];
	return dirPath;
}

std::string FrameworkInclude::GetDirectoryFromFile(std::string path)
{
	std::vector<std::string> splitNodes = SimpleFilesystem::splitPath(path);
	std::string directoryPath;
	for (size_t i = 0; i < splitNodes.size() - 1; i++)
	{
		directoryPath += splitNodes[i] + "/";
	}
	return directoryPath;
}

HRESULT FrameworkInclude::Open(D3D_INCLUDE_TYPE IncludeType, LPCSTR pFileName, LPCVOID pParentData, LPCVOID* ppData, UINT* pBytes)
{
	std::string filePath;
	if (IncludeType == D3D_INCLUDE_LOCAL) {
		std::string filename = std::string(pFileName);
		std::string fullPath = SHADERPATH_HLSL + getDirectoryQueuePath() + filename;
		filePath = fullPath;
		pushDirectory(GetDirectoryFromFile(filename)); // Push Queue
		//ErrorLogger::logWarning("Reading Shader File: " + std::string(filePath)); // DEBUG
	}
	else if (IncludeType == D3D_INCLUDE_SYSTEM) {
		ErrorLogger::logError("Tried to open .hlsli header file from system path. System paths not supported! Use relative paths instead.");
		return E_FAIL;
	}
	else
		return E_FAIL;
	// Check if file exists
	if (SimpleFilesystem::fileExists(filePath) == false) {
		ErrorLogger::logError("Couldn't find .hlsli header file! \'" + std::string(filePath) + "\'");
		return E_FAIL;
	}

	std::ifstream file(filePath, std::ios::binary);
	file.seekg(0, std::ios::end);
	size_t length = file.tellg();
	file.seekg(0, std::ios::beg);

	*pBytes = UINT(length);
	char* data = reinterpret_cast<char*>(std::malloc(*pBytes));
	file.read(data, *pBytes);
	*ppData = data;
	return S_OK;
}

HRESULT FrameworkInclude::Close(LPCVOID pData)
{
	if (pData == nullptr)
		return E_FAIL;
	//ErrorLogger::logWarning("Closing shader file!"); // DEBUG
	popDirectory(); // Pop Queue
	std::free(const_cast<void*>(pData));
	return S_OK;
}
