#pragma once

#include "EnigmaKey.h"
#include <string>
#include <map>
#include <vector>
#include <cctype> // для toupper, isalpha

class EnigmaMachine {
private:
    // Прямые проводки роторов (I-VIII)
    std::string wiring[9];
    // Обратные проводки роторов (для обратного прохода)
    char inverseWiring[9][26];
    // Позиции выступов (turnover notches) для каждого ротора
    char notches[9];
    // ID текущих роторов (1-8)
    int rotorIds[3];
    // Кольцевые установки (0-25)
    int rings[3];
    // Текущие позиции роторов (0-25)
    int positions[3];
    // Коммутационная панель (plugboard)
    std::map<char, char> plugs;
    // Рефлектор (UKW-B)
    std::string reflector;

    // Инициализация проводок роторов
    void InitWirings();
    // Поворот роторов перед обработкой буквы
    void Rotate();
    // Прямой проход через ротор (клавиатура -> рефлектор)
    int PassForward(int c, int rotor);
    // Обратный проход через ротор (рефлектор -> лампочки)
    int PassBackward(int c, int rotor);
    // Обработка одного символа (внутренний метод)
    int ProcessChar(int c);

public:
    // Конструктор с ключом
    EnigmaMachine(const EnigmaKey& key);
    // Установка нового ключа
    void SetKey(const EnigmaKey& key);
    // Сброс к указанному ключу
    void Reset(const EnigmaKey& key);
    // Основной метод шифрования/дешифрования
    std::string Encrypt(const std::string& text);
    // Быстрое шифрование числового представления текста (для взлома)
    std::vector<int> EncryptFast(const std::vector<int>& input);


    // Получение текущего состояния (для визуализации)
    void GetCurrentState(EnigmaKey& outKey) const {
        for (int i = 0; i < 3; ++i) {
            outKey.rotors[i] = rotorIds[i];
            outKey.ring[i] = 'A' + rings[i];
            outKey.pos[i] = 'A' + positions[i];
        }
        outKey.plugboard.clear();
        for (const auto& p : plugs) {
            if (p.first < p.second) { // избегаем дублирования (типо если у нас есть a-b и b-a берем ту где первая буква меньше
                outKey.plugboard.push_back({ p.first, p.second });
            }
        }
    }
    // Получение текущих позиций роторов в виде строки
    std::string GetPositions() const {
        std::string result;
        for (int i = 0; i < 3; ++i) {
            result += char('A' + positions[i]);
            if (i < 2) result += ' ';
        }
        return result;
    }
    // Получение ID роторов в виде строки
    std::string GetRotorIds() const {
        return std::to_string(rotorIds[0]) + " " +
            std::to_string(rotorIds[1]) + " " +
            std::to_string(rotorIds[2]);
    }
    // Тестирование машины
    bool RunSelfTest() {
        EnigmaKey key;
        key.rotors[0] = 1; key.rotors[1] = 2; key.rotors[2] = 3;
        key.ring[0] = 'A'; key.ring[1] = 'A'; key.ring[2] = 'A';
        key.pos[0] = 'A'; key.pos[1] = 'A'; key.pos[2] = 'A';
        EnigmaMachine machine(key);
        std::string result = machine.Encrypt("AAAAA");
        return result == "BDZGO";
    }
    // Проверка корректности установки роторов
    bool ValidateRotors() const {
        if (rotorIds[0] == rotorIds[1] ||
            rotorIds[0] == rotorIds[2] ||
            rotorIds[1] == rotorIds[2]) {
            return false;
        }
        for (int i = 0; i < 3; ++i) {
            if (rotorIds[i] < 1 || rotorIds[i] > 8) {
                return false;
            }
        }
        return true;
    }
    // Добавление соединения на коммутационной панели
    void AddPlug(char c1, char c2) {
        c1 = std::toupper(c1);
        c2 = std::toupper(c2);
        if (c1 != c2 && std::isalpha(c1) && std::isalpha(c2)) {
            // Удаляем старые соединения этих букв
            if (plugs.count(c1)) {
                char old = plugs[c1];
                plugs.erase(old);
                plugs.erase(c1);
            }
            if (plugs.count(c2)) {
                char old = plugs[c2];
                plugs.erase(old);
                plugs.erase(c2);
            }
            // Добавляем новое соединение
            plugs[c1] = c2;
            plugs[c2] = c1;
        }
    }
    // Очистка коммутационной панели
    void ClearPlugs() {
        plugs.clear();
    }
    // Получение количества соединений на коммутационной панели
    int GetPlugCount() const {
        return static_cast<int>(plugs.size() / 2);
    }
    // метод для шифрования одной буквы (для визуализации)
    char EncryptSingleChar(char ch) {
        if (!std::isalpha(ch)) return ch;
        int c = std::toupper(ch) - 'A';
        int encrypted = ProcessChar(c);
        return 'A' + encrypted;
    }
    // Возвращает текущий ключ (для plugboard в визуализации)
    EnigmaKey GetKey() const {
        EnigmaKey key;
        for (int i = 0; i < 3; ++i) {
            key.rotors[i] = rotorIds[i];
            key.ring[i] = 'A' + rings[i];
            key.pos[i] = 'A' + positions[i];
        }
        key.plugboard.clear();
        for (const auto& p : plugs) {
            if (p.first < p.second) { // избегаем дублирования
                key.plugboard.push_back({ p.first, p.second });
            }
        }
        return key;
    }
    // Деструктор
    ~EnigmaMachine() = default;
    // Копирование запрещено
    EnigmaMachine(const EnigmaMachine&) = delete;
    EnigmaMachine& operator=(const EnigmaMachine&) = delete;
    // Перемещение
    EnigmaMachine(EnigmaMachine&&) = default;
    EnigmaMachine& operator=(EnigmaMachine&&) = default;
};