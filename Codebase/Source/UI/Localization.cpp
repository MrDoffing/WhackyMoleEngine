#include "pch.h"
#include "Localization.h"
#include <fstream>
#include <Windows.h>
#include <sstream>
#include <codecvt>
#include <locale>
#include "steam_api.h"
#include <iostream>
#include "ErrorLogger.h"
#include <chrono>
#include <iomanip>
#include <filesystem>

std::unordered_map<std::string, std::unordered_map<std::string, std::string>> Localization::m_translations;
std::string Localization::m_currentLanguage = "sv";

void Localization::initialize() {
    m_languageFilePath = "Assets/UI/Localization/en.json";
    
    // Clear the lost keys file at startup
    std::ofstream clearFile("lost_keys.txt", std::ios::trunc);
    if (clearFile.is_open()) {
        clearFile.close();
    }
    
    // Try to get language from Steam if available
    if (SteamAPI_Init() && SteamApps()) {       
        const char* steamLanguage = SteamApps()->GetCurrentGameLanguage(); //While this should be used, it is not working todo: fix this
        if (steamLanguage) {
            // Map Steam language codes to our language codes
            std::string langCode = steamLanguage;
            if (langCode == "arabic") langCode = "ar";
            else if (langCode == "bulgarian") langCode = "bg-BG";
            else if (langCode == "czech") langCode = "cs-CZ";
            else if (langCode == "danish") langCode = "da-DK";
            else if (langCode == "german") langCode = "de-DE";
            else if (langCode == "greek") langCode = "el-GR";
            else if (langCode == "english") langCode = "en";
            else if (langCode == "spanish") langCode = "es-ES";
            else if (langCode == "latam") langCode = "es-MX";
            else if (langCode == "finnish") langCode = "fi-FI";
            else if (langCode == "french") langCode = "fr-FR";
            else if (langCode == "hungarian") langCode = "hu-HU";
            else if (langCode == "indonesian") langCode = "id-ID";
            else if (langCode == "italian") langCode = "it-IT";
            else if (langCode == "japanese") langCode = "ja-JP";
            else if (langCode == "koreana") langCode = "ko-KR";
            else if (langCode == "norwegian") langCode = "nb-NO";
            else if (langCode == "dutch") langCode = "nl-NL";
            else if (langCode == "polish") langCode = "pl-PL";
            else if (langCode == "brazilian") langCode = "pt-BR";
            else if (langCode == "portuguese") langCode = "pt-PT";
            else if (langCode == "romanian") langCode = "ro-RO";
            else if (langCode == "russian") langCode = "ru-RU";
            else if (langCode == "swedish") langCode = "sv-SE";
            else if (langCode == "turkish") langCode = "tr-TR";
            else if (langCode == "schinese") langCode = "zh-Hans-CN";
            else if (langCode == "tchinese") langCode = "zh-Hant-TW";
            else langCode = "en"; // Default to English if language not supported
            
            m_currentLanguage = langCode;
        }
    }
    
    std::filesystem::path langPath = "Assets/UI/Localization/" + m_currentLanguage + ".json";
    loadLanguageFile(langPath);
}

void Localization::loadLanguageFile(const std::filesystem::path& filePath) {
    std::ifstream file(filePath);
    if (!file.is_open()) {
        return;
    }

    Json::Value root;
    Json::Reader reader;
    if (!reader.parse(file, root)) {
        return;
    }

    // Extract language code from filename (e.g., "en.json" -> "en")
    std::string langCode = filePath.stem().string();
    m_translations[langCode].clear();

    // Helper function to process nested objects
    std::function<void(const Json::Value&, const std::string&)> processNode = [&](const Json::Value& node, const std::string& prefix) {
        if (node.isObject()) {
            for (const auto& key : node.getMemberNames()) {
                std::string newPrefix = prefix.empty() ? key : prefix + "." + key;
                processNode(node[key], newPrefix);
            }
        } else if (node.isString()) {
            m_translations[langCode][prefix] = node.asString();
        }
    };

    // Process the root node
    processNode(root, "");
}

std::wstring Localization::getWString(const std::wstring& key) {
    std::string keyStr = convertToString(key);
    auto langIt = m_translations.find(m_currentLanguage);
    if (langIt != m_translations.end()) {
        auto transIt = langIt->second.find(keyStr);
        if (transIt != langIt->second.end()) {
            return convertToWString(transIt->second);
        }
        else {
            ErrorLogger::logWarning("Translation not found for key: " + keyStr + " in language: " + m_currentLanguage);
#ifdef _DEBUG
            logMissingKey(keyStr, m_currentLanguage);
#endif
        }
    }
    else {
        ErrorLogger::logWarning("Language not found: " + m_currentLanguage);
    }
    return key;
}

std::string Localization::getString(const std::wstring& key) {
    return convertToString(getWString(key));
}

void Localization::setLanguage(const std::string& languageCode) {
    m_currentLanguage = languageCode;
    
    // Construct the path to the language file
    std::filesystem::path langPath = m_languageFilePath.parent_path() / (languageCode + ".json");
    loadLanguageFile(langPath);
}

std::wstring Localization::convertToWString(const std::string& str) {
    if (str.empty()) return std::wstring();
    int size_needed = MultiByteToWideChar(CP_UTF8, 0, &str[0], (int)str.size(), NULL, 0);
    std::wstring wstrTo(size_needed, 0);
    MultiByteToWideChar(CP_UTF8, 0, &str[0], (int)str.size(), &wstrTo[0], size_needed);
    return wstrTo;
}

std::string Localization::convertToString(const std::wstring& wstr) {
    if (wstr.empty()) return std::string();
    int size_needed = WideCharToMultiByte(CP_UTF8, 0, &wstr[0], (int)wstr.size(), NULL, 0, NULL, NULL);
    std::string strTo(size_needed, 0);
    WideCharToMultiByte(CP_UTF8, 0, &wstr[0], (int)wstr.size(), &strTo[0], size_needed, NULL, NULL);
    return strTo;
}

void Localization::logMissingKey(const std::string& key, const std::string& language) {
    const std::string filename = "lost_keys.txt";
    
    // Check if key already exists in the file
    std::ifstream checkFile(filename);
    if (checkFile.is_open()) {
        std::string line;
        while (std::getline(checkFile, line)) {
            if (line == key) {
                checkFile.close();
                return; // Key already exists, don't add it again
            }
        }
        checkFile.close();
    }
    
    // Open file in append mode and add the key
    std::ofstream file(filename, std::ios::app);
    if (file.is_open()) {
        file << key << std::endl;
        file.close();
    }
}