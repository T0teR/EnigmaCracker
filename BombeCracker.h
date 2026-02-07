#pragma once

#include "EnigmaKey.h"
#include "BombeGraph.h"
#include <string>
#include <vector>

class BombeCracker {
public: 
    // 1. Построение графа циклов из шифротекста и crib
    BombeGraph BuildCycleGraph(const std::string& ciphertext,
        const std::string& crib,
        int cribPosition);

    // 2. Поиск непротиворечивых ключей через анализ графа
    std::vector<EnigmaKey> FindConsistentKeys(const BombeGraph& graph);

    // 3. Главный метод взлома
    EnigmaKey Crack(const std::string& ciphertext,
        const std::string& crib,
        int cribPosition = 0);
};