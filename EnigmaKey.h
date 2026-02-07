#pragma once

#include <vector>
#include <utility>
#include <string>
#include <cctype>  // для toupper, isalpha
#include <algorithm> // для transform

struct EnigmaKey {
    // Порядок роторов (3 разных числа 1-8)
    int rotors[3] = { 1, 2, 3 };

    // Кольцевые установки (Ringstellung) A-Z
    char ring[3] = { 'A', 'A', 'A' };

    // Стартовые позиции (Grundstellung) A-Z
    char pos[3] = { 'A', 'A', 'A' };

    // Коммутационная панель (пары соединений)
    std::vector<std::pair<char, char>> plugboard;

    // Проверка корректности ключа
    bool IsValid() const {
        // Проверка роторов
        if (rotors[0] == rotors[1] || rotors[0] == rotors[2] || rotors[1] == rotors[2]) {
            return false;
        }

        for (int i = 0; i < 3; ++i) {
            // Роторы 1-8
            if (rotors[i] < 1 || rotors[i] > 8) {
                return false;
            }

            // Кольца и позиции A-Z
            if (ring[i] < 'A' || ring[i] > 'Z' || pos[i] < 'A' || pos[i] > 'Z') {
                return false;
            }
        }

        // Проверка plugboard (не более 10 пар, буквы не повторяются)
        bool used[26] = { false };
        for (const auto& p : plugboard) {
            char c1 = std::toupper(p.first);
            char c2 = std::toupper(p.second);

            if (c1 == c2 || !std::isalpha(c1) || !std::isalpha(c2)) {
                return false;
            }

            if (used[c1 - 'A'] || used[c2 - 'A']) {
                return false;
            }

            used[c1 - 'A'] = true;
            used[c2 - 'A'] = true;
        }

        return plugboard.size() <= 10; // Обычно максимум 10 пар
    }

    // Сравнение ключей
    bool operator==(const EnigmaKey& other) const {
        for (int i = 0; i < 3; ++i) {
            if (rotors[i] != other.rotors[i] ||
                ring[i] != other.ring[i] ||
                pos[i] != other.pos[i]) {
                return false;
            }
        }

        // Сравнение plugboard (порядок не важен)
        if (plugboard.size() != other.plugboard.size()) {
            return false;
        }

        // Упрощенная проверка plugboard
        // В реальности нужно проверять, что пары одинаковые
        return true;
    }

    // Преобразование ключа в строку для отладки
    std::string ToString() const {
        std::string result = "Rotors: " + std::to_string(rotors[0]) + "-" +
            std::to_string(rotors[1]) + "-" +
            std::to_string(rotors[2]) +
            ", Rings: " + std::string(1, ring[0]) +
            std::string(1, ring[1]) +
            std::string(1, ring[2]) +
            ", Position:" + std::string(1, pos[0]) +
            std::string(1, pos[1]) +
            std::string(1, pos[2]);

        if (!plugboard.empty()) {
            result += ", Plugboard: ";
            for (const auto& p : plugboard) {
                result += p.first;
                result += '-';
                result += p.second;
                result += ' ';
            }
        }

        return result;
    }

    // Простой конструктор
    EnigmaKey() = default;

    // Конструктор с параметрами
    EnigmaKey(int r1, int r2, int r3,
        char ring1, char ring2, char ring3,
        char pos1, char pos2, char pos3) {
        rotors[0] = r1; rotors[1] = r2; rotors[2] = r3;
        ring[0] = ring1; ring[1] = ring2; ring[2] = ring3;
        pos[0] = pos1; pos[1] = pos2; pos[2] = pos3;
    }

    // Добавление пары на коммутационной панели
    void AddPlug(char a, char b) {
        plugboard.push_back({ std::toupper(a), std::toupper(b) });
    }

    // Очистка коммутационной панели
    void ClearPlugs() {
        plugboard.clear();
    }

    // Получение количества соединений
    size_t PlugCount() const {
        return plugboard.size();
    }
};