#pragma once

#include "EnigmaKey.h"
#include "EnigmaMachine.h"
#include "LazySequence.h"
#include "BombeCracker.h"
#include "RegexChecker.h"
#include <string>
#include <vector>

class EnigmaCracker {
public:
    size_t checkedKeys = 0;

    EnigmaKey Crack(const std::string& ciphertext,
        const std::string& crib,
        int cribPosition = -1);
    
    EnigmaKey CrackTest(const std::string& ciphertext,
        const std::string& crib,
        int cribPosition = -1);

    EnigmaKey CrackBruteForce(const std::string& ciphertext,
        const std::string& crib,
        int cribPosition);

    EnigmaKey CrackFreqOnly(const std::string& ciphertext, const std::string& crib);

    double ScoreText(const std::string& text);

    bool CheckCrib(const std::string& text, const std::string& crib, int pos);

private:
    static const EnigmaKey TEST_KEY;

    BombeCracker bombe;
    RegexChecker regexChecker;

    bool TestKey(const EnigmaKey& key,
        const std::string& ciphertext,
        const std::string& crib,
        int cribPos,
        std::string& decrypted);

    // Генератор для LazySequence — перебор роторов + колец + позиций
    static EnigmaKey GenerateKeyAtIndex(int index);
};