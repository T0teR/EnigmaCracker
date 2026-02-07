#pragma once
#include <regex>
#include <string>

class RegexChecker {
public:
    bool IsMeaningful(const std::string& text) {
        // ѕростой чек на наличие пробелов и слов
        return std::regex_search(text, std::regex("[A-Z]{5,} [A-Z]{5,}"));
    }
};