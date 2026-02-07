#pragma once
#include <iostream>
#include <functional>

template <class T>
class Stream {
private:
    std::istream& in;
    std::function<T(std::string)> parse;

public:
    Stream(std::istream& input, std::function<T(std::string)> p) : in(input), parse(p) {}

    T Next() {
        std::string line;
        if (std::getline(in, line)) return parse(line);
        throw std::out_of_range("End");
    }
};