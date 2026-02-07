#pragma once

#include <string>
#include <vector>
#include <fstream>
#include <iomanip>
#include <sstream>
#include "EnigmaKey.h"

struct AlgorithmResult {
    std::string name;
    double timeMs;
    size_t checkedKeys;
    bool foundCrib;
    double score;
    std::string status;
    EnigmaKey foundKey;
    std::string decryptedText;
};

class HtmlReportGenerator {
public:
    static bool GenerateReport(
        const std::string& ciphertext,
        const std::string& crib,
        const std::vector<AlgorithmResult>& results,
        const std::string& filename = "comparison_report.html"
    );

private:
    static void WriteHeader(std::ofstream& html);
    static void WriteResultsTable(std::ofstream& html, const std::vector<AlgorithmResult>& results);
    static void WriteGraphSection(std::ofstream& html);
    static void WriteStatistics(std::ofstream& html, const std::vector<AlgorithmResult>& results);
    static void WriteConclusion(std::ofstream& html, const std::vector<AlgorithmResult>& results);
    static void WriteFooter(std::ofstream& html);
    static void WriteScripts(std::ofstream& html, const std::vector<AlgorithmResult>& results);
    static void WriteGraphSection(std::ofstream& html,
        const std::string& ciphertext,
        const std::string& crib);
    static std::string GetCurrentDateTime();
};