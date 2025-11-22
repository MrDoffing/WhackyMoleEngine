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
#include "Settings.h"
#include "UIEvents.h"

std::unordered_map<std::string, std::unordered_map<std::string, std::string>> Localization::m_translations;
std::string Localization::m_currentLanguage = "en";

void Localization::initialize() {
    m_languageFilePath = "Assets/UI/Localization/en.json";

#ifdef DEV_MODE
    // Clear the lost keys file at startup
    std::ofstream clearFile("lost_keys.txt", std::ios::trunc);
    if (clearFile.is_open()) {
        clearFile.close();
    }
#endif

    auto mapSteamLanguage = [](const std::string& steamCode) -> std::string {
        if (steamCode == "arabic") return "ar";
        if (steamCode == "bulgarian") return "bg-BG";
        if (steamCode == "czech") return "cs-CZ";
        if (steamCode == "danish") return "da-DK";
        if (steamCode == "german") return "de-DE";
        if (steamCode == "greek") return "el-GR";
        if (steamCode == "english") return "en";
        if (steamCode == "spanish") return "es-ES";
        if (steamCode == "latam") return "es-MX";
        if (steamCode == "finnish") return "fi-FI";
        if (steamCode == "french") return "fr-FR";
        if (steamCode == "hungarian") return "hu-HU";
        if (steamCode == "indonesian") return "id-ID";
        if (steamCode == "italian") return "it-IT";
        if (steamCode == "japanese") return "ja-JP";
        if (steamCode == "koreana") return "ko-KR";
        if (steamCode == "norwegian") return "nb-NO";
        if (steamCode == "dutch") return "nl-NL";
        if (steamCode == "polish") return "pl-PL";
        if (steamCode == "brazilian") return "pt-BR";
        if (steamCode == "portuguese") return "pt-PT";
        if (steamCode == "romanian") return "ro-RO";
        if (steamCode == "russian") return "ru-RU";
        if (steamCode == "swedish") return "sv-SE";
        if (steamCode == "turkish") return "tr-TR";
        if (steamCode == "schinese") return "zh-Hans-CN";
        if (steamCode == "ukrainian") return "uk-UA";
        if (steamCode == "tchinese") return "zh-Hant-TW";
        return "en";
    };

    std::string steamLanguageCode = "en";
    if (SteamAPI_Init() && SteamApps()) {
        const char* steamLanguage = SteamApps()->GetCurrentGameLanguage();
        if (steamLanguage) {
            steamLanguageCode = mapSteamLanguage(steamLanguage);
        }
    }

    const std::string storedPreference = Settings::getPreferredLanguageCode();
    const bool prefersSteam = storedPreference.empty() || storedPreference == "STEAM";
    std::string desiredLanguage = prefersSteam ? steamLanguageCode : storedPreference;

    // Build the map from human-readable language name (from JSON) to file path
    buildLanguageNameMap();

    const std::filesystem::path languagesDirectory = m_languageFilePath.empty()
        ? std::filesystem::path("Assets/UI/Localization")
        : m_languageFilePath.parent_path();

    auto languageExists = [&](const std::string& code) -> bool {
        if (code.empty()) {
            return false;
        }
        return std::filesystem::exists(languagesDirectory / (code + ".json"));
    };

    if (!languageExists(desiredLanguage)) {
        if (!prefersSteam) {
            ErrorLogger::logWarning("Preferred language '" + storedPreference + "' missing. Falling back to Steam language.");
            Settings::setPreferredLanguageCode("STEAM");
        }
        desiredLanguage = steamLanguageCode;
    }

    if (!languageExists(desiredLanguage)) {
        if (desiredLanguage != "en") {
            ErrorLogger::logWarning("Steam language '" + steamLanguageCode + "' missing. Falling back to English.");
        }
        desiredLanguage = "en";
        if (!languageExists(desiredLanguage)) {
            ErrorLogger::logError("English localization file is missing. Localization cannot proceed.");
            return;
        }
    }

    m_currentLanguage = desiredLanguage;
    std::filesystem::path langPath = languagesDirectory / (m_currentLanguage + ".json");
    m_languageFilePath = langPath;
    loadLanguageFile(langPath);
}

void Localization::loadLanguageFile(const std::filesystem::path& filePath) {
    std::ifstream file(filePath);
    if (!file.is_open()) {
        return;
    }

    // Set locale to C to ensure locale-independent number parsing (avoids comma decimal separator issues)
    std::locale oldLocale = std::locale::global(std::locale("C"));
    Json::Value root;
    Json::Reader reader;
    bool parseSuccess = reader.parse(file, root);
    std::locale::global(oldLocale); // Restore previous locale
    
    if (!parseSuccess) {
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
            std::wstring rawText = convertToWString(transIt->second);
            return toSentenceCase(rawText);
        }
        else {
            ErrorLogger::logWarning("Translation not found for key: " + keyStr + " in language: " + m_currentLanguage);
#ifdef DEV_MODE
            logMissingKey(keyStr, m_currentLanguage);
#endif
        }
    }
    else {
        ErrorLogger::logWarning("Language not found: " + m_currentLanguage);
    }
    return toSentenceCase(key);
}

std::string Localization::getString(const std::wstring& key) {
    return convertToString(getWString(key));
}

std::wstring Localization::getWStringForButton(const std::wstring& key) {
    std::string keyStr = convertToString(key);
    auto langIt = m_translations.find(m_currentLanguage);
    if (langIt != m_translations.end()) {
        auto transIt = langIt->second.find(keyStr);
        if (transIt != langIt->second.end()) {
            std::wstring rawText = convertToWString(transIt->second);
            return toButtonCase(rawText);
        }
        else {
            ErrorLogger::logWarning("Translation not found for key: " + keyStr + " in language: " + m_currentLanguage);
#ifdef DEV_MODE
            logMissingKey(keyStr, m_currentLanguage);
#endif
        }
    }
    else {
        ErrorLogger::logWarning("Language not found: " + m_currentLanguage);
    }
    // If translation not found, return key as-is (don't transform localization keys)
    return key;
}

std::string Localization::getStringForButton(const std::wstring& key) {
    return convertToString(getWStringForButton(key));
}

void Localization::setLanguage(const std::string& languageCode) {
    m_currentLanguage = languageCode;
    
    // Construct the path to the language file
    std::filesystem::path langPath = m_languageFilePath.parent_path() / (languageCode + ".json");
    m_languageFilePath = langPath;
    loadLanguageFile(langPath);

    LocalizationChangedEvent evt;
    evt.languageCode = languageCode;
    evt.dispatch();
}

void Localization::buildLanguageNameMap()
{
    m_languageNameToPath.clear();

    std::filesystem::path directoryPath = m_languageFilePath.empty() ? std::filesystem::path("Assets/UI/Localization") : m_languageFilePath.parent_path();
    if (!std::filesystem::exists(directoryPath))
    {
        return;
    }

    for (const auto& entry : std::filesystem::directory_iterator(directoryPath))
    {
        if (!entry.is_regular_file())
        {
            continue;
        }

        const std::filesystem::path& path = entry.path();
        if (path.extension() != ".json")
        {
            continue;
        }

        std::ifstream file(path);
        if (!file.is_open())
        {
            continue;
        }

        // Set locale to C to ensure locale-independent number parsing (avoids comma decimal separator issues)
        std::locale oldLocale = std::locale::global(std::locale("C"));
        Json::Value root;
        Json::Reader reader;
        bool parseSuccess = reader.parse(file, root);
        std::locale::global(oldLocale); // Restore previous locale
        
        if (!parseSuccess)
        {
            continue;
        }

        const Json::Value& languageName = root["language"];
        if (languageName.isString())
        {
            m_languageNameToPath[languageName.asString()] = path;
        }
    }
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

std::wstring Localization::toButtonCase(const std::wstring& text) {
    if (text.empty()) {
        return text;
    }
    
    // Use Windows API for proper Unicode uppercase conversion
    // Only characters that have an uppercase equivalent are converted
    // Characters without uppercase equivalents (punctuation, numbers, Chinese, Japanese, Arabic, etc.) remain unchanged
    int length = LCMapStringW(LOCALE_USER_DEFAULT, LCMAP_UPPERCASE, text.c_str(), (int)text.length(), nullptr, 0);
    if (length > 0) {
        std::wstring result;
        result.resize(length);
        LCMapStringW(LOCALE_USER_DEFAULT, LCMAP_UPPERCASE, text.c_str(), (int)text.length(), &result[0], length);
        return result;
    }
    
    return text;
}

std::wstring Localization::toSentenceCase(const std::wstring& text) {
    if (text.empty()) {
        return text;
    }
    
    std::wstring result = text;
    
    // Find the first Unicode letter character and uppercase it
    for (size_t i = 0; i < result.length(); ++i) {
        wchar_t c = result[i];
        
        // Use Windows API to check if character is a letter (Unicode-aware)
        if (IsCharAlphaW(c)) {
            // Convert just this character to uppercase using Windows API
            wchar_t charBuffer[2] = { c, L'\0' };
            int length = LCMapStringW(LOCALE_USER_DEFAULT, LCMAP_UPPERCASE, charBuffer, 1, nullptr, 0);
            if (length > 0) {
                std::vector<wchar_t> upperBuffer(length + 1);
                LCMapStringW(LOCALE_USER_DEFAULT, LCMAP_UPPERCASE, charBuffer, 1, upperBuffer.data(), length);
                upperBuffer[length] = L'\0';
                
                // Replace with uppercase version if different
                if (upperBuffer[0] != c) {
                    result[i] = upperBuffer[0];
                }
            }
            // Found and processed the first letter, stop processing
            break;
        }
    }
    
    return result;
}