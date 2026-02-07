#pragma once

#include <map>
#include <string>

template <class T, class BinType = char>
class Histogram {
public:
    std::map<BinType, int> counts;

    // Добавление данных в гистограмму
    void Add(const std::string& text);

    // Вывод гистограммы на консоль
    void Print() const;
};