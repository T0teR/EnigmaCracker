#include "Histogram.h"
#include <iostream>
#include <algorithm>
#include <cctype>

using namespace std;

template <class T, class BinType>
void Histogram<T, BinType>::Add(const string& text) {
    string s = text;
    transform(s.begin(), s.end(), s.begin(), ::toupper);
    for (char c : s) {
        if (isalpha(c)) {
            counts[static_cast<BinType>(c)]++;
        }
    }
}

template <class T, class BinType>
void Histogram<T, BinType>::Print() const {
    cout << "Frequency histogram:\n";
    for (const auto& p : counts) {
        cout << p.first << ": " << p.second << "\n";
    }
    int low = 0, high = 0;
    for (const auto& p : counts) {
        if (p.first <= 'M') low += p.second;
        else high += p.second;
    }
    cout << "A-M: " << low << "   N-Z: " << high << "\n";
}

template class Histogram<char>;