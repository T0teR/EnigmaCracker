#include "EnigmaCracker.h"
#include <iostream>
#include <cctype>
#include <algorithm>
#include <chrono>
#include <set>
#include <iomanip>  //  ФОРМАТИРОВАНИЕ но немного не получилось

using namespace std;
using namespace chrono;

const EnigmaKey EnigmaCracker::TEST_KEY = { 1, 2, 3, 'A', 'A', 'A', 'B', 'E', 'K' };


// просто обнуляет счетчик попыток и вызывает основной метод грубой силы
EnigmaKey EnigmaCracker::Crack(const string& ciphertext, const string& crib, int cribPosition) {
    checkedKeys = 0;
    return CrackBruteForce(ciphertext, crib, cribPosition);
}



// Ищет известные слова в тексте.
bool ContainsWords(const string& text) {
    set<string> dict = { "HELLO", "CRIB", "TEST", "WORLD", "ENIGMA" };
    string word;
    for (char c : text) {
        if (isalpha(c)) word += c;
        else {
            if (!word.empty() && dict.count(word)) return true;
            word.clear();
        }
    }
    return !word.empty() && dict.count(word);
}


double EnigmaCracker::ScoreText(const std::string& text) {
    if (text.empty()) return 0.0;

    // Частоты букв в английском (в процентах)
    const double englishFreq[26] = { 8.17,1.49,2.78,4.25,12.70,2.23,2.02,6.09,6.97,0.15,
                             0.77,4.03,2.41,6.75,7.51,1.93,0.10,5.99,6.33,9.06,
                             2.76,0.98,2.36,0.15,1.97,0.07 };

    // Считаем буквы в тексте
    int counts[26] = { 0 };
    int total = 0;
    for (char c : text) {
        if (isalpha(c)) {
            counts[toupper(c) - 'A']++;
            total++;
        }
    }
    if (total == 0) return 0.0;

    // Статистика "хи-квадрат" (чем меньше, тем лучше)
    double chiScore = 0.0;
    for (int i = 0; i < 26; ++i) {
        double expected = englishFreq[i] * total / 100.0; // Ожидаемое 
        double diff = counts[i] - expected;   // Разница с реальным
        chiScore += (diff * diff) / (expected + 1e-5);  // избежим деления на 0 и Суммируем квадраты
    }
    chiScore = 1.0 / (1.0 + chiScore / 100.0);  // нормализация 0-говно 1-успех

    double score = chiScore * 0.7;  // базовая частотная оценка

    // Дополнительный бонус за осмысленность (И-11)
    if (regexChecker.IsMeaningful(text)) score += 0.15;
    if (ContainsWords(text)) score += 0.15;

    return std::min(1.0, score);
}

bool EnigmaCracker::CheckCrib(const string& text, const string& crib, int pos) {
    if (pos < 0 || pos + static_cast<int>(crib.length()) > static_cast<int>(text.length())) {
        return false;
    }
    return text.substr(pos, crib.length()) == crib;
}


// передает работу bombecrackera для дальнейшего сравнения двух методов
EnigmaKey EnigmaCracker::CrackTest(const string& ciphertext, const string& crib, int cribPosition) {
    return bombe.Crack(ciphertext, crib, cribPosition);
}


EnigmaKey EnigmaCracker::CrackBruteForce(const std::string& ciphertext,
    const std::string& crib,
    int cribPosition) {
    std::cout << " Hacking launch: lazy generation + Bombe dropout...\n";

    checkedKeys = 0;
    size_t rejectedByBombe = 0;
    EnigmaKey bestKey;
    double bestScore = -1.0;
    string bestDecrypted;


    // 1. Bombe анализирует граф и отсеивает противоречия
    BombeGraph graph = bombe.BuildCycleGraph(ciphertext, crib, cribPosition >= 0 ? cribPosition : 0);
    auto consistentCandidates = bombe.FindConsistentKeys(graph);

    rejectedByBombe = 1000000 - consistentCandidates.size();

    std::cout << " Bombe eliminated ~" << rejectedByBombe << " combinations\n";
    std::cout << " There are still candidates left after the dropout: " << consistentCandidates.size() << "\n";

    if (!consistentCandidates.empty()) {
        std::cout << " We use the keys suggested by Bombe...\n";
        for (const auto& key : consistentCandidates) {
            string dec;
            if (TestKey(key, ciphertext, crib, cribPosition, dec)) {
                std::cout << " SUCCESS! The key was found by Bombe\n";
                return key;
            }



            double sc = ScoreText(dec);
            if (sc > bestScore) {
                bestScore = sc;
                bestKey = key;
                bestDecrypted = dec;
            }
            checkedKeys++;
        }
    }

    std::cout << " Moving on to lazy iteration (limit 10_000 )\n";

    LazySequence<EnigmaKey> lazyKeys([](int idx, const LazySequence<EnigmaKey>* self) {
        return EnigmaCracker::GenerateKeyAtIndex(idx);
        }, true);

    const size_t MAX_CHECKS = 10000;

    vector<int> positions;
    if (cribPosition == -1) {   // Ищем crib во всех возможных позициях
        for (int p = 0; p <= static_cast<int>(ciphertext.size() - crib.size()); ++p) {
            positions.push_back(p);
        }
    }
    else {
        positions.push_back(cribPosition);  // Только одна позиция
    }

    for (size_t i = 0; i < MAX_CHECKS; ++i) {
        EnigmaKey key = lazyKeys.Get(static_cast<int>(i));

        for (int pos : positions) {
            string decrypted;
            if (TestKey(key, ciphertext, crib, pos, decrypted)) {
                std::cout << "\n";
                std::cout << " SUCCESS! The correct key was found on the attempt " << (i + 1) << "\n";
                return key;
            }

            double score = ScoreText(decrypted);
            if (score > bestScore) {
                bestScore = score;
                bestKey = key;
                bestDecrypted = decrypted;
            }

            checkedKeys++;
        }

        if (i % 1000 == 0 && i > 0) {
            std::cout << " Verified " << checkedKeys << " keys...\n";
        }
    }

    std::cout << "\n";
    std::cout << " The best candidate found (score = " << std::fixed << std::setprecision(1) << bestScore << "):\n";
    std::cout << " " << bestKey.ToString() << "\n";
    std::cout << " Decoding: " << bestDecrypted << "\n";

    return bestKey;
}



bool EnigmaCracker::TestKey(const EnigmaKey& key,
    const string& ciphertext,
    const string& crib,
    int cribPos,
    string& decrypted) {   // decrypted возвращается по ссылке, чтобы можно было использовать результат
    EnigmaMachine machine(key);   // 1. Создаём машину с этим ключом
    decrypted = machine.Encrypt(ciphertext);  // 2. Расшифровываем
    return CheckCrib(decrypted, crib, cribPos);  // 3. Ищем crib
}



EnigmaKey EnigmaCracker::CrackFreqOnly(const std::string& ciphertext, const std::string& crib) {
    std::cout << "   Launching frequency analysis (without using crib)...\n";

    if (ciphertext.empty() || ciphertext.size() < 10) {
        std::cout << "     The text is too short -> random key\n";  
        EnigmaKey randomKey(1, 2, 3, 'A', 'A', 'A',
            'A' + (rand() % 26), 'A' + (rand() % 26), 'A' + (rand() % 26));
        return randomKey;
    }

    // Эталонные частоты английского
    const double englishFreq[26] = {
        8.17, 1.49, 2.78, 4.25, 12.70, 2.23, 2.02, 6.09, 6.97, 0.15,
        0.77, 4.03, 2.41, 6.75, 7.51, 1.93, 0.10, 5.99, 6.33, 9.06,
        2.76, 0.98, 2.36, 0.15, 1.97, 0.07
    };

    int counts[26] = { 0 };
    int total = 0;
    for (char c : ciphertext) {
        if (isalpha(c)) {
            counts[toupper(c) - 'A']++;
            total++;
        }
    }

    if (total == 0) return EnigmaKey(1, 2, 3, 'A', 'A', 'A', 'A', 'A', 'A');

    double observed[26];
    for (int i = 0; i < 26; ++i) {
        observed[i] = (counts[i] * 100.0) / total;
    }

    EnigmaKey bestKey;
    double bestScore = -1.0;
    size_t checked = 0;
    const size_t MAX_ATTEMPTS = 3000;

    for (int p0 = 0; p0 < 26; ++p0) {
        for (int p1 = 0; p1 < 26; ++p1) {
            for (int p2 = 0; p2 < 26; ++p2) {
                if (checked >= MAX_ATTEMPTS) goto finish;

                EnigmaKey key;
                key.rotors[0] = 1; key.rotors[1] = 2; key.rotors[2] = 3;
                key.ring[0] = key.ring[1] = key.ring[2] = 'A';
                key.pos[0] = 'A' + p0;
                key.pos[1] = 'A' + p1;
                key.pos[2] = 'A' + p2;

                EnigmaMachine machine(key);
                std::string decrypted = machine.Encrypt(ciphertext);

                double score = ScoreText(decrypted) * 100.0;

                if (decrypted.find(crib) != std::string::npos) {
                    score += 30.0;  // бонус, если случайно нашёл crib
                }

                if (score > bestScore) {
                    bestScore = score;
                    bestKey = key;
                }

                checked++;
            }
        }
    }

finish:

    std::cout << " Verified " << checked << " options. The best score: "
        << std::fixed << std::setprecision(1) << bestScore << "\n";
    return bestKey;
}


//Формула превращает индекс в комбинацию:index →[роторы, кольца, позиции]

EnigmaKey EnigmaCracker::GenerateKeyAtIndex(int index) {
    EnigmaKey k;

    // Роторы: перебираем уникальные комбинации из 1..8 
    int rot_idx = index / (26*26*26 * 26*26*26);  // грубо, для демонстрации
    k.rotors[0] = 1 + (rot_idx / (7*6)) % 8;
    k.rotors[1] = 1 + (rot_idx / 6) % 7;
    if (k.rotors[1] >= k.rotors[0]) k.rotors[1]++;
    k.rotors[2] = 1 + rot_idx % 6;
    if (k.rotors[2] >= k.rotors[0]) k.rotors[2]++;
    if (k.rotors[2] >= k.rotors[1]) k.rotors[2]++;

    // Кольца (Ringstellung): 
    int ring_part = (index / (26*26*26)) % (26*26*26);
    k.ring[0] = 'A' + (ring_part / (26*26)) % 26;
    k.ring[1] = 'A' + (ring_part / 26) % 26;
    k.ring[2] = 'A' + ring_part % 26;

    // Позиции (Grundstellung): 
    int pos_part = index % (26*26*26);
    k.pos[0] = 'A' + (pos_part / (26*26)) % 26;
    k.pos[1] = 'A' + (pos_part / 26) % 26;
    k.pos[2] = 'A' + pos_part % 26;

    return k;
}