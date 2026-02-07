#include "EnigmaMachine.h"
#include <cctype>
#include <algorithm>
#include <iostream>
#include <stdexcept>

using namespace std;

EnigmaMachine::EnigmaMachine(const EnigmaKey& key) {
    // Проверка и инициализация
    for (int i = 0; i < 3; ++i) {
        if (key.rotors[i] < 1 || key.rotors[i] > 8) {
            throw invalid_argument("Роторы должны быть от 1 до 8");
        }
        rotorIds[i] = key.rotors[i];
        rings[i] = key.ring[i] - 'A';
        positions[i] = key.pos[i] - 'A';
    }

    // Проверяем что роторы разные
    if (rotorIds[0] == rotorIds[1] || rotorIds[0] == rotorIds[2] || rotorIds[1] == rotorIds[2]) {
        throw invalid_argument("Роторы должны быть разными");
    }

    InitWirings();
}

void EnigmaMachine::InitWirings() {
    // Прямые проводки роторов
    wiring[1] = "EKMFLGDQVZNTOWYHXUSPAIBRCJ";  // I
    wiring[2] = "AJDKSIRUXBLHWTMCQGZNPYFVOE";  // II  
    wiring[3] = "BDFHJLCPRTXVZNYEIWGAKMUSQO";  // III
    wiring[4] = "ESOVPZJAYQUIRHXLNFTGKDCMWB";  // IV
    wiring[5] = "VZBRGITYUPSDNHLXAWMJQOFECK";  // V
    wiring[6] = "JPGVOUMFYQBENHZRDKASXLICTW";  // VI
    wiring[7] = "NZJHGRCXMYSWBOUFAIVLPEKDQT";  // VII
    wiring[8] = "FKQHTLXOCBJSPDZRAMEWNIUYGV";  // VIII

    // Выступы для переключения
    notches[1] = 'Q';  // I
    notches[2] = 'E';  // II
    notches[3] = 'V';  // III
    notches[4] = 'J';  // IV
    notches[5] = 'Z';  // V
    notches[6] = 'Z';  // VI
    notches[7] = 'Z';  // VII
    notches[8] = 'Z';  // VIII

    // Рефлектор UKW-B
    reflector = "YRUHQSLDPXNGOKMIEBFZCWVJAT";

    // Создаем обратные таблицы
    for (int i = 1; i <= 8; ++i) {
        for (int j = 0; j < 26; ++j) {
            char c = wiring[i][j];
            inverseWiring[i][c - 'A'] = 'A' + j;
        }
    }
}

void EnigmaMachine::SetKey(const EnigmaKey& key) {
    for (int i = 0; i < 3; ++i) {
        positions[i] = key.pos[i] - 'A';
    }
}

void EnigmaMachine::Rotate() {
    // Смотрим, на зазубринках ли роторы?
    bool middleAtNotch = (positions[1] == (notches[rotorIds[1]] - 'A'));
    bool rightAtNotch = (positions[2] == (notches[rotorIds[2]] - 'A'));

    // Правый всегда поворачивается
    positions[2] = (positions[2] + 1) % 26;

    // Double-step механизм
    if (rightAtNotch || middleAtNotch) {     // Если правый на зазубринке ИЛИ средний уже на зазубринке
        positions[1] = (positions[1] + 1) % 26;
        if (middleAtNotch) {    // Если средний тоже на зазубринке → крутится и левый
            positions[0] = (positions[0] + 1) % 26;
        }
    }
}

int EnigmaMachine::ProcessChar(int c) {
    // 1. Plugboard вход
    if (plugs.find('A' + c) != plugs.end()) {
        c = plugs['A' + c] - 'A';
    }

    // 2. Поворот перед обработкой
    Rotate();

    // 3. Прямой проход через роторы
    c = PassForward(c, 2);
    c = PassForward(c, 1);
    c = PassForward(c, 0);

    // 4. Рефлектор
    c = reflector[c] - 'A';

    // 5. Обратный проход
    c = PassBackward(c, 0);
    c = PassBackward(c, 1);
    c = PassBackward(c, 2);

    // 6. Plugboard выход
    if (plugs.find('A' + c) != plugs.end()) {
        c = plugs['A' + c] - 'A';
    }

    return c;
}

int EnigmaMachine::PassForward(int c, int rotor) {
    int rotorId = rotorIds[rotor];  // Какой ротор?
    int offset = (positions[rotor] - rings[rotor] + 26) % 26;

    // С учётом вращения и кольца
    int idx = (c + offset) % 26;             // Входная буква со сдвигом
    char out = wiring[rotorId][idx];          // Прямая замена
    return (out - 'A' - offset + 26) % 26;        // Обратный сдвиг
}


// тоже самое, но используется обратная таблица 
int EnigmaMachine::PassBackward(int c, int rotor) {
    int rotorId = rotorIds[rotor];
    int offset = (positions[rotor] - rings[rotor] + 26) % 26;  // positions — что видно в окошке; rings — внутренний сдвиг; Разница = реальный сдвиг алфавита
    int idx = (c + offset) % 26;
    char out = inverseWiring[rotorId][idx];
    return (out - 'A' - offset + 26) % 26;
}



string EnigmaMachine::Encrypt(const string& text) {
    string result;
    result.reserve(text.length());     // Заранее резервируем память

    for (char ch : text) {
        if (!isalpha(ch)) continue;      // Пропускаем не-буквы

        ch = toupper(ch);     // Всё в верхний регистр
        int c = ch - 'A';    // Буква → число (0-25)
        c = ProcessChar(c);
        result.push_back('A' + c);     //в обратку число буква
    }

    return result;
}

// Быстрое шифрование блока текста (для взлома)
vector<int> EnigmaMachine::EncryptFast(const vector<int>& input) {
    vector<int> result;
    result.reserve(input.size());

    for (int c : input) {
        result.push_back(ProcessChar(c));
    }

    return result;
}

void EnigmaMachine::Reset(const EnigmaKey& key) {
    for (int i = 0; i < 3; ++i) {
        positions[i] = key.pos[i] - 'A';   // Возвращаем стартовые позиции
    }
}