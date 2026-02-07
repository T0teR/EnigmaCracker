#include "ConsoleUI.h"
#include "EnigmaMachine.h"
#include "EnigmaCracker.h"
#include "Histogram.h"
#include "LazySequence.h"
#include "PerformanceLogger.h"
#include "EnigmaVisualizer.h"

#include <iostream>
#include <string>
#include <vector>
#include <chrono>
#include <fstream>
#include <algorithm>
#include <cctype>
#include <iomanip>
#include <sstream>
#include <thread>
#include <windows.h>     // для цвета и UTF-8
#include <limits>        // для numeric_limits
#include <ios>           // для streamsize (иногда нужно явно)
#include <numeric>       // иногда нужно для numeric_limits

using namespace std;
//using std::numeric_limits;
//using std::streamsize;

// Функции для цвета консоли (Windows)
void SetConsoleColor(int color) {
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    SetConsoleTextAttribute(hConsole, color);
}


void ResetConsoleColor() {
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), 7); // белый (стандартный)
}

void ConsoleUI::ShowMenu() {
    cout << "\n=== Симулятор и взломщик Enigma M3 ===\n";
    cout << "1. Режим симулятора (шифрование/дешифрование)\n";
    cout << "2. Режим взлома (поиск ключа по crib)\n";
    cout << "3. Сравнение алгоритмов (по времени)\n";
    cout << "4. Запуск тестов\n";
    cout << "5. Графическая визуализация (SFML)\n";  // НОВЫЙ ПУНКТ
    cout << "6. Выход\n";
    cout << "Выбор: ";
}


void ConsoleUI::ModeSimulator() {
    cout << "\n--- Режим симулятора (шифрование/дешифрование) ---\n\n";

    EnigmaKey key;

    cout << "Порядок роторов (3 числа 1-8, пример: 1 2 3): ";
    cin >> key.rotors[0] >> key.rotors[1] >> key.rotors[2];
    cin.ignore(10000, '\n');  // простая очистка буфера

    cout << "Кольцевые установки (3 буквы A-Z, пример: A A A): ";
    string ringInput;
    getline(cin, ringInput);
    transform(ringInput.begin(), ringInput.end(), ringInput.begin(), ::toupper);
    ringInput.erase(remove_if(ringInput.begin(), ringInput.end(), ::isspace), ringInput.end());
    if (ringInput.length() >= 3) {
        key.ring[0] = ringInput[0];
        key.ring[1] = ringInput[1];
        key.ring[2] = ringInput[2];
    }
    else {
        key.ring[0] = key.ring[1] = key.ring[2] = 'A';
    }

    cout << "Стартовые позиции (3 буквы A-Z, пример: B E K): ";
    string posInput;
    getline(cin, posInput);
    transform(posInput.begin(), posInput.end(), posInput.begin(), ::toupper);
    posInput.erase(remove_if(posInput.begin(), posInput.end(), ::isspace), posInput.end());
    if (posInput.length() >= 3) {
        key.pos[0] = posInput[0];
        key.pos[1] = posInput[1];
        key.pos[2] = posInput[2];
    }
    else {
        key.pos[0] = key.pos[1] = key.pos[2] = 'A';
    }

    cout << "\nPlugboard (до 10 пар, пример: AB CD EF или A-B C-D, Enter = пусто): ";
    string plugInput;
    getline(cin, plugInput);

    key.plugboard.clear();
    string cleaned;
    for (char c : plugInput) {
        if (isalpha(c)) cleaned += toupper(c);
    }
    for (size_t i = 0; i + 1 < cleaned.size(); i += 2) {
        char a = cleaned[i];
        char b = cleaned[i + 1];
        if (a == b) continue;

        bool used = false;
        for (const auto& p : key.plugboard) {
            if (p.first == a || p.first == b || p.second == a || p.second == b) {
                used = true;
                break;
            }
        }
        if (used || key.plugboard.size() >= 10) continue;
        key.plugboard.emplace_back(a, b);
    }

    // Показываем настройки
    cout << "\nНастройки машины:\n";
    cout << "  Роторы: " << key.rotors[0] << " " << key.rotors[1] << " " << key.rotors[2] << "\n";
    cout << "  Кольца: " << key.ring[0] << " " << key.ring[1] << " " << key.ring[2] << "\n";
    cout << "  Позиции: " << key.pos[0] << " " << key.pos[1] << " " << key.pos[2] << "\n";
    cout << "  Plugboard (" << key.plugboard.size() << " пар): ";
    if (key.plugboard.empty()) {
        cout << "пусто\n";
    }
    else {
        for (const auto& p : key.plugboard) {
            cout << p.first << p.second << " ";
        }
        cout << "\n";
    }

    EnigmaMachine machine(key);

    cout << "\nВведите текст для шифрования (латинские буквы): ";
    string text;
    getline(cin, text);

    cout << "\nШифрование началось...\n\n";

    string encrypted;
    encrypted.reserve(text.size());

    // Анимация шифрования по буквам
    for (char ch : text) {
        if (!isalpha(ch)) {
            encrypted += ch;
            cout << ch;  // выводим не-буквы сразу
            continue;
        }

        ch = toupper(ch);

        // Анимация вращения роторов
        cout << "\rРоторы: " << key.pos[0] << " -> " << (char)('A' + (rand() % 26)) << "  "
            << key.pos[1] << " -> " << (char)('A' + (rand() % 26)) << "  "
            << key.pos[2] << " -> " << (char)('A' + (rand() % 26));
        SetConsoleColor(14); // жёлтый для роторов
        cout << "   ";
        ResetConsoleColor();
        this_thread::sleep_for(chrono::milliseconds(60));

        // Шифруем букву
        char out = machine.EncryptSingleChar(ch);
        encrypted += out;

        // Анимация лампочки
        cout << "\rЛампочка: ";
        SetConsoleColor(10); // зелёный для лампочки
        cout << out << " горит!";
        ResetConsoleColor();
        cout << "   (была " << ch << ")";
        this_thread::sleep_for(chrono::milliseconds(120));
    }

    cout << "\n\nШифротекст: " << encrypted << "\n";

    // Проверка дешифрования
    machine.Reset(key);
    string decrypted = machine.Encrypt(encrypted);
    cout << "Дешифровка обратно: " << decrypted << "\n";

    if (decrypted == text) {
        cout << "(дешифровка совпала )\n";
    }
    else {
        cout << "(ошибка дешифровки — проверьте настройки)\n";
    }

    cout << "\n";
}


void ConsoleUI::ModeCracker() {
    cout << "\n--- Режим взлома ---\n";

    cout << "Шифротекст: ";
    string ciphertext;
    getline(cin, ciphertext);
    transform(ciphertext.begin(), ciphertext.end(), ciphertext.begin(), ::toupper);
    ciphertext.erase(remove_if(ciphertext.begin(), ciphertext.end(), [](char c) { return !isalpha(c); }), ciphertext.end());

    cout << "Crib: ";
    string crib;
    getline(cin, crib);
    transform(crib.begin(), crib.end(), crib.begin(), ::toupper);
    crib.erase(remove_if(crib.begin(), crib.end(), [](char c) { return !isalpha(c); }), crib.end());

    cout << "Позиция crib (-1 = авто): ";
    int cribPos;
    cin >> cribPos;
    cin.ignore();

    cout << "\nЗапуск...\n";
    auto start = chrono::high_resolution_clock::now();
    EnigmaKey found = cracker.Crack(ciphertext, crib, cribPos);
    auto end = chrono::high_resolution_clock::now();
    double timeMs = chrono::duration<double, milli>(end - start).count();

    EnigmaMachine machine(found);
    string decrypted = machine.Encrypt(ciphertext);

    cout << "\n=== Результат ===\n";
    cout << "Время: " << fixed << setprecision(2) << timeMs << " мс\n";
    cout << "Ключ: роторы " << found.rotors[0] << "-" << found.rotors[1] << "-" << found.rotors[2]
        << ", кольца " << found.ring[0] << found.ring[1] << found.ring[2]
        << ", позиции " << found.pos[0] << found.pos[1] << found.pos[2] << "\n";
    cout << "Расшифровка: " << decrypted << "\n";
    cout << "Crib найден: " << (decrypted.find(crib) != string::npos ? "Да" : "Нет") << "\n";
    cout << "Score: " << fixed << setprecision(1) << cracker.ScoreText(decrypted) * 100 << "/100\n";
}


void ConsoleUI::ModeCompareAlgorithms() {

    std::cout << "              COMPARISON OF HACKING ALGORITHMS\n";


    std::string ciphertext, crib;
    std::cout << " Ciphertext: ";
    std::getline(std::cin >> std::ws, ciphertext);
    std::transform(ciphertext.begin(), ciphertext.end(), ciphertext.begin(), ::toupper);
    ciphertext.erase(std::remove_if(ciphertext.begin(), ciphertext.end(),
        [](char c) { return !std::isalpha(c); }), ciphertext.end());

    std::cout << " Crib: ";
    std::getline(std::cin, crib);
    std::transform(crib.begin(), crib.end(), crib.begin(), ::toupper);
    crib.erase(std::remove_if(crib.begin(), crib.end(),
        [](char c) { return !std::isalpha(c); }), crib.end());

    if (ciphertext.empty() || crib.empty() || ciphertext.size() < crib.size()) {
        std::cout << " Input error\n";
        return;
    }


    std::cout << "               STARTING TESTING...\n";


    std::vector<AlgorithmResult> results;

    // 1. Bombe + crib алгоритм
    {
        std::cout << " Launching the Bombe + crib algorithm...\n";
        auto start = std::chrono::high_resolution_clock::now();
        cracker.checkedKeys = 0;
        EnigmaKey keyBombe = cracker.Crack(ciphertext, crib, -1);
        auto end = std::chrono::high_resolution_clock::now();
        double tBombe = std::chrono::duration<double, std::milli>(end - start).count();

        EnigmaMachine mBombe(keyBombe);
        std::string decBombe = mBombe.Encrypt(ciphertext);
        bool hasCribBombe = (decBombe.find(crib) != std::string::npos);
        double scoreBombe = cracker.ScoreText(decBombe) * 100.0;

        results.push_back({
            "Bombe + crib",
            tBombe,
            cracker.checkedKeys,
            hasCribBombe,
            scoreBombe,
            hasCribBombe ? "Success" : "Not found",
            keyBombe,
            decBombe
            });

        std::cout << "     Time: " << std::fixed << std::setprecision(1) << tBombe << " ms\n";
        std::cout << "    Keys checked: " << cracker.checkedKeys << "\n";
        std::cout << "    Score: " << std::fixed << std::setprecision(1) << scoreBombe << "/100\n";
        std::cout << "   " << (hasCribBombe ? " Crib found" : " Crib Not found") << "\n";
        std::cout << "\n";
    }

    // 2. Частотный анализ
    {
        std::cout << " Launching frequency analysis...\n";
        auto start = std::chrono::high_resolution_clock::now();
        EnigmaKey keyFreq = cracker.CrackFreqOnly(ciphertext, crib);
        auto end = std::chrono::high_resolution_clock::now();
        double tFreq = std::chrono::duration<double, std::milli>(end - start).count();

        EnigmaMachine mFreq(keyFreq);
        std::string decFreq = mFreq.Encrypt(ciphertext);
        bool hasCribFreq = (decFreq.find(crib) != std::string::npos);
        double scoreFreq = cracker.ScoreText(decFreq) * 100.0;

        results.push_back({
            "Frequency analysis",
            tFreq,
            3000,  // Фиксированное значение для частотного анализа
            hasCribFreq,
            scoreFreq,
            hasCribFreq ? "Success" : "Not found",
            keyFreq,
            decFreq
            });

        std::cout << "     Time: " << std::fixed << std::setprecision(1) << tFreq << " ms\n";
        std::cout << "    Keys checked: 3000\n";
        std::cout << "   Score: " << std::fixed << std::setprecision(1) << scoreFreq << "/100\n";
        std::cout << "   " << (hasCribFreq ? " Crib found" : " Crib Not found") << "\n";
        std::cout << "\n";
    }

    // Вывод результатов в консоль

    std::cout << "                 TEST RESULTS\n";

    std::cout << std::left << std::setw(25) << "algorithm"
        << std::setw(12) << "TIME (ms)"
        << std::setw(15) << "KEYS"
        << std::setw(10) << "CRIB"
        << std::setw(12) << "SCORE"
        << "status\n";
    std::cout << std::string(80, '─') << "\n";

    for (const auto& r : results) {
        std::cout << std::left
            << std::setw(25) << r.name
            << std::setw(12) << std::fixed << std::setprecision(1) << r.timeMs
            << std::setw(15) << r.checkedKeys
            << std::setw(10) << (r.foundCrib ? " Yes" : " No")
            << std::setw(12) << std::fixed << std::setprecision(1) << r.score
            << (r.status == "Success" ? "Y ": "N ")<< r.status << "\n";
    }


    // Создание HTML отчета
    std::cout << "\n Creating an HTML report...\n";
    if (HtmlReportGenerator::GenerateReport(ciphertext, crib, results, "enigma_comparison_report.html")) {
        std::cout << " The report was saved successfully: enigma_comparison_report.html\n";
        std::cout << "   Open the file in a browser to view it.\n";
    }
    else {
        std::cout << " Error when creating the report\n";
    }

    // Показать лучший алгоритм
    auto bestAlgo = std::max_element(results.begin(), results.end(),
        [](const AlgorithmResult& a, const AlgorithmResult& b) {
            if (a.foundCrib != b.foundCrib) return !a.foundCrib;
            return a.score < b.score;
        });

    std::cout << "\n THE BEST ALGORITHM: " << bestAlgo->name << "\n";
    std::cout << "   Key: " << bestAlgo->foundKey.ToString() << "\n";
    std::cout << "   Decoding: " << bestAlgo->decryptedText << "\n";
}


void ConsoleUI::ModeTests() {
    cout << "\n=== Тесты ===\n";

    bool allOk = true;
    int testNum = 1;

    auto runTest = [&](bool condition, const string& message) {
        cout << "Тест " << testNum++ << ": " << message;
        if (condition) {
            cout << " OK\n";
        }
        else {
            cout << " ОШИБКА\n";
            allOk = false;
        }
        };

    // Тест 1: Базовое шифрование
    {
        EnigmaKey key;
        key.rotors[0] = 1; key.rotors[1] = 2; key.rotors[2] = 3;
        key.ring[0] = 'A'; key.ring[1] = 'A'; key.ring[2] = 'A';
        key.pos[0] = 'A'; key.pos[1] = 'A'; key.pos[2] = 'A';

        EnigmaMachine machine(key);
        string enc = machine.Encrypt("AAAAA");
        machine.Reset(key);
        string dec = machine.Encrypt(enc);

        runTest(dec == "AAAAA", "Базовое шифрование");
    }

    // Тест 2: Конкретный пример
    {
        EnigmaKey key;
        key.rotors[0] = 1; key.rotors[1] = 2; key.rotors[2] = 3;
        key.ring[0] = 'A'; key.ring[1] = 'A'; key.ring[2] = 'A';
        key.pos[0] = 'B'; key.pos[1] = 'E'; key.pos[2] = 'K';

        EnigmaMachine machine(key);
        string enc = machine.Encrypt("HELLOCRIBTEST");
        string expected = "RQVESZNWAENHP";

        runTest(enc == expected, "Тестовый пример шифрования");
    }

    // Тест 3: Быстрый взлом (ограниченный по времени)
    {
        cout << "Тест 3: Быстрый взлом... ";

        string cipher = "RQVESZNWAENHP";
        string crib = "CRIB";

        // Используем тестовый метод
        auto start = chrono::high_resolution_clock::now();
        EnigmaKey found = cracker.CrackTest(cipher, crib);
        auto end = chrono::high_resolution_clock::now();

        double timeMs = chrono::duration<double, milli>(end - start).count();

        if (timeMs < 1000) { // Не более 1 секунды
            EnigmaMachine machine(found);
            string decrypted = machine.Encrypt(cipher);

            if (decrypted.find(crib) != string::npos) {
                cout << "найден crib за " << timeMs << " мс OK\n";
            }
            else {
                cout << "crib не найден ОШИБКА\n";
                allOk = false;
            }
        }
        else {
            cout << "таймаут ОШИБКА\n";
            allOk = false;
        }
    }

    // Тест 4: LazySequence
    {
        LazySequence<char> seq([](int idx, const LazySequence<char>* self) {
            return 'A' + (idx % 26);
            });

        bool ok = true;
        for (int i = 0; i < 5; i++) {
            if (seq.Get(i) != 'A' + (i % 26)) {
                ok = false;
                break;
            }
        }

        runTest(ok, "LazySequence работает");
    }

    // Тест 5: Гистограмма
    {
        Histogram<char> hist;
        hist.Add("HELLO");
        hist.Add("WORLD");

        bool ok = (hist.counts['L'] == 3 && hist.counts['O'] == 2);
        runTest(ok, "Гистограмма считает правильно");
    }

    cout << "\n" << string(50, '=') << "\n";
    cout << "ИТОГ: " << (allOk ? "ВСЕ ТЕСТЫ ПРОЙДЕНЫ" : "ЕСТЬ ОШИБКИ") << "\n";
}



void ConsoleUI::ModeVisualizer() {
    cout << "\n=== ENIGMA INTERACTIVE VISUALIZER  ===\n\n";

    EnigmaKey key;

    cout << "Initial Enigma Settings:\n";
    cout << "Rotors (3 numbers 1-8, e.g., 1 2 3): ";
    cin >> key.rotors[0] >> key.rotors[1] >> key.rotors[2];
    cin.ignore(10000, '\n');

    cout << "Rings (3 letters A-Z, e.g., A A A): ";
    string ringInput;
    getline(cin, ringInput);
    transform(ringInput.begin(), ringInput.end(), ringInput.begin(), ::toupper);
    ringInput.erase(remove_if(ringInput.begin(), ringInput.end(), ::isspace), ringInput.end());
    if (ringInput.length() >= 3) {
        key.ring[0] = ringInput[0];
        key.ring[1] = ringInput[1];
        key.ring[2] = ringInput[2];
    }
    else {
        key.ring[0] = key.ring[1] = key.ring[2] = 'A';
    }

    cout << "Positions (3 letters A-Z, e.g., B E K): ";
    string posInput;
    getline(cin, posInput);
    transform(posInput.begin(), posInput.end(), posInput.begin(), ::toupper);
    posInput.erase(remove_if(posInput.begin(), posInput.end(), ::isspace), posInput.end());
    if (posInput.length() >= 3) {
        key.pos[0] = posInput[0];
        key.pos[1] = posInput[1];
        key.pos[2] = posInput[2];
    }
    else {
        key.pos[0] = key.pos[1] = key.pos[2] = 'A';
    }

    cout << "Initial plugboard (optional, e.g., AB CD EF): ";
    string plugInput;
    getline(cin, plugInput);

    key.plugboard.clear();
    string cleaned;
    for (char c : plugInput) {
        if (isalpha(c)) cleaned += toupper(c);
    }
    for (size_t i = 0; i + 1 < cleaned.size(); i += 2) {
        char a = cleaned[i];
        char b = cleaned[i + 1];
        if (a == b) continue;

        bool used = false;
        for (const auto& p : key.plugboard) {
            if (p.first == a || p.first == b || p.second == a || p.second == b) {
                used = true;
                break;
            }
        }
        if (used || key.plugboard.size() >= 10) continue;
        key.plugboard.emplace_back(a, b);
    }

    cout << "\n=== FINAL SETTINGS ===\n";
    cout << "Rotors: " << key.rotors[0] << " " << key.rotors[1] << " " << key.rotors[2] << "\n";
    cout << "Rings: " << key.ring[0] << " " << key.ring[1] << " " << key.ring[2] << "\n";
    cout << "Positions: " << key.pos[0] << " " << key.pos[1] << " " << key.pos[2] << "\n";
    cout << "Plugboard: ";
    if (key.plugboard.empty()) cout << "none";
    for (const auto& p : key.plugboard) {
        cout << p.first << p.second << " ";
    }
    cout << "\n";

    cout << "\n=== LAUNCHING INTERACTIVE VISUALIZER ===\n";
    cout << "Features included:\n";
    cout << "1. Real-time encryption (type letters)\n";
    cout << "2. Interactive plugboard editor (click letters to connect!)\n";
    cout << "3. Visual rotor animations\n";
    cout << "4. Glowing lamp effects\n";
    cout << "5. Resizable window (drag edges/corners)\n";
    cout << "6. Two modes: Encrypting and Plugboard Editing\n";
    cout << "\nControls:\n";
    cout << "1 - Switch to Encryption mode\n";
    cout << "2 - Switch to Plugboard Editing mode\n";
    cout << "C - Clear all plugboard connections\n";
    cout << "ESC - Exit visualizer\n";
    cout << "Click letters - Create/remove plugboard connections\n";
    cout << "Drag window edges - Resize window\n\n";

    try {
        EnigmaVisualizer visualizer(key);
        visualizer.Run();
    }
    catch (const std::exception& e) {
        cout << "Error launching visualizer: " << e.what() << "\n";
    }

    cout << "\nReturning to main menu...\n";
}



void ConsoleUI::Run() {
    int choice;
    do {
        ShowMenu();
        cin >> choice;
        cin.ignore();

        switch (choice) {
        case 1: ModeSimulator(); break;
        case 2: ModeCracker(); break;
        case 3: ModeCompareAlgorithms(); break;
        case 4: ModeTests(); break;
        case 5: ModeVisualizer(); break;  
        case 6: cout << "Выход.\n"; break;
        default: cout << "Неверный выбор.\n";
        }
    } while (choice != 6);
}
