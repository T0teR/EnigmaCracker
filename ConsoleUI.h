#pragma once

#include <iostream>
#include <string>
#include <vector>
#include <chrono>
#include <fstream>
#include "EnigmaMachine.h"
#include "EnigmaCracker.h"
#include "LazySequence.h"
#include "Histogram.h"
#include "PerformanceLogger.h"
#include "HtmlReportGenerator.h"  // Добавляем новый заголовочный файл

class ConsoleUI {
private:
    EnigmaCracker cracker;

    void ShowMenu();
    void ModeSimulator();
    void ModeCracker();
    void ModeCompareAlgorithms();
    void ModeTests();
    void ModeVisualizer();
    void ExportCSV(const std::vector<std::pair<double, double>>& data, const std::string& filename);

public:
    void Run();
};