#pragma once
#include <iostream>
#include <Windows.h>
#include <string>

namespace Logger {
	static std::string filenameInPath(std::string filepath) {
		size_t idx = filepath.find_last_of("/\\");
		return filepath.substr(idx + 1);
	}
	/*
	* messageAttribute: 15 -> white, 6 -> yellow, 4 -> red
	*/
	static void PrintColoredMessage(std::string MACRO_FILE, int MACRO_LINE, std::string message, WORD messageAttribute) {
		HANDLE console = GetStdHandle(STD_OUTPUT_HANDLE);
		SetConsoleTextAttribute(console, messageAttribute); // 15->white, 6->yellow, 4->red
		std::cout << "(" << filenameInPath(MACRO_FILE) << ":" << MACRO_LINE << ") " << message << std::endl;
		SetConsoleTextAttribute(console, 15); // 15 = White
		__FILE__;
	}
	static void PrintColoredErrorCode(std::string MACRO_FILE, int MACRO_LINE, std::string message, int errorCode, WORD messageAttribute) {
		HANDLE console = GetStdHandle(STD_OUTPUT_HANDLE);
		SetConsoleTextAttribute(console, messageAttribute); // 15->white, 6->yellow, 4->red
		std::cout << "(" << filenameInPath(MACRO_FILE) << ":" << MACRO_LINE << " Error_Code " << int(errorCode) << ") " << message << std::endl;
		SetConsoleTextAttribute(console, 15); // 15 = White
	}
}

#define LOG_MESSAGE(message) Logger::PrintColoredMessage(__FILE__, __LINE__, message, 15);
#define LOG_MESSAGE_CODE(message, errorCode) Logger::PrintColoredErrorCode(__FILE__, __LINE__, message, errorCode, 15);

#define LOG_WARNING(message) Logger::PrintColoredMessage(__FILE__, __LINE__, message, 6);
#define LOG_WARNING_CODE(message, errorCode) Logger::PrintColoredErrorCode(__FILE__, __LINE__, message, errorCode, 6);

#define LOG_ERROR(message) Logger::PrintColoredMessage(__FILE__, __LINE__, message, 4);
#define LOG_ERROR_CODE(message, errorCode) Logger::PrintColoredErrorCode(__FILE__, __LINE__, message, errorCode, 4);

#define LOG_ASSERT(expr) if (!(expr)) Logger::PrintColoredMessage(__FILE__, __LINE__, "Assert failed: " + std::string(#expr), 4);
