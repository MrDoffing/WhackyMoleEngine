#pragma once
#include <string>
#include <unordered_map>
#include <memory>
#include <filesystem>
#include <functional>
#include "../../JsonCpp/include/json/json.h"
#include "../../JsonCpp/include/json/reader.h"
#include "../../JsonCpp/include/json/value.h"

class Localization {
public:
    static Localization& getInstance() {
        static Localization instance;
        return instance;
    }

    void initialize();
    static std::wstring getWString(const std::wstring& key);
    static std::string getString(const std::wstring& key);
    static std::wstring getWStringForButton(const std::wstring& key);
    static std::string getStringForButton(const std::wstring& key);
    static std::wstring toButtonCase(const std::wstring& text);
    static std::wstring toSentenceCase(const std::wstring& text);
    void setLanguage(const std::string& languageCode);
    std::string getCurrentLanguage() const { return m_currentLanguage; }
    const std::unordered_map<std::string, std::filesystem::path>& getLanguageNameToPath() const { return m_languageNameToPath; }

private:
    Localization() = default;
    ~Localization() = default;
    Localization(const Localization&) = delete;
    Localization& operator=(const Localization&) = delete;

    void loadLanguageFile(const std::filesystem::path& filePath);
    void buildLanguageNameMap();
    static std::wstring convertToWString(const std::string& str);
    static std::string convertToString(const std::wstring& wstr);
    static void logMissingKey(const std::string& key, const std::string& language);

    static std::unordered_map<std::string, std::unordered_map<std::string, std::string>> m_translations;
    static std::string m_currentLanguage;
    std::filesystem::path m_languageFilePath;
    std::unordered_map<std::string, std::filesystem::path> m_languageNameToPath;
}; 