#pragma once
#include <chrono>
#include <vector>
#include <string>
#include <fstream>
#include <iostream>
#include <iomanip>

class PerformanceLogger {
private:
    struct Measurement {
        std::string algorithm;
        double timeMs;
        size_t dataSize;
    };

    std::vector<Measurement> measurements;

public:
    void AddMeasurement(const std::string& algo, double timeMs, size_t size) {
        measurements.push_back({ algo, timeMs, size });
    }

    void ExportToCSV(const std::string& filename) {
        std::ofstream file(filename);
        file << "Algorithm,TimeMs,DataSize\n";
        for (const auto& m : measurements) {
            file << m.algorithm << "," << m.timeMs << "," << m.dataSize << "\n";
        }
        file.close();
    }

    void PrintReport() const {
        std::cout << "\n=== Отчет о производительности ===\n";
        std::cout << std::setw(20) << "Алгоритм"
            << std::setw(15) << "Время (мс)"
            << std::setw(15) << "Размер данных\n";
        std::cout << std::string(50, '-') << "\n";

        for (const auto& m : measurements) {
            std::cout << std::setw(20) << m.algorithm
                << std::setw(15) << std::fixed << std::setprecision(2) << m.timeMs
                << std::setw(15) << m.dataSize << "\n";
        }
    }
};