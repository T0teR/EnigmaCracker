#pragma once
#include <vector>
#include <functional>
#include <stdexcept>

template <class T>
class LazySequence {
private:
    mutable std::vector<T> materialized;
    std::function<T(int, const LazySequence<T>*)> generator;
    bool infinite = true;
    size_t knownSize = 0;

    void Materialize(size_t index) const {
        while (materialized.size() <= index) {
            T next = generator(materialized.size(), this);
            materialized.push_back(next);
        }
    }

public:
    LazySequence() = default;

    LazySequence(const T* items, size_t count) : infinite(false), knownSize(count) {
        materialized.assign(items, items + count);
    }

    LazySequence(std::function<T(int, const LazySequence<T>*)> gen, bool inf = true) : generator(gen), infinite(inf) {}

    LazySequence(const LazySequence& other) = default;

    T GetFirst() const {
        Materialize(0);
        return materialized[0];
    }

    T GetLast() const {
        if (infinite) throw std::logic_error("Infinite");
        Materialize(knownSize - 1);
        return materialized.back();
    }

    T Get(int index) const {
        Materialize(index);
        return materialized[index];
    }
};