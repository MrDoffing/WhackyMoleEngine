#pragma once

#define SHADERPATH_HLSL "Source/Shaders/hlsl/"

class FrameworkInclude : public ID3DInclude
{
private:
    std::vector<std::string> m_directoryQueue; // Handles include hierarchy of shader files

private:
    void pushDirectory(std::string path);
    void popDirectory();
    std::string getDirectoryQueuePath() const;

    static std::string GetDirectoryFromFile(std::string path);

public:
    HRESULT Open(D3D_INCLUDE_TYPE IncludeType, LPCSTR pFileName, LPCVOID pParentData, LPCVOID* ppData, UINT* pBytes) override;
    HRESULT Close(LPCVOID pData) override;
};