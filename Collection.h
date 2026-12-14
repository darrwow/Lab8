#pragma once
#include <iostream>
#include <algorithm>
#include <memory>
#include <vector>

// Коллекция объектов. Раньше внутри был самодельный динамический массив,
// теперь хранение отдано std::vector (он сам увеличивается, сам освобождает память).
// Внешний интерфейс остался прежним, поэтому остальной код менять не пришлось.
template <typename T>
class Collection {
private:
    std::vector<std::unique_ptr<T>> data;

public:
    Collection() = default;

    Collection(const Collection&) = delete;
    Collection& operator=(const Collection&) = delete;

    bool add(std::unique_ptr<T> item);
    bool removeAt(int index);
    T* get(int index) const;

    template <typename Predicate>
    int findIndex(Predicate pred) const;

    int getCount() const;
    void clear();
    void swap(Collection& other) noexcept;
    void print(std::ostream& out) const;

    // итераторы нужны, чтобы к коллекции можно было применять алгоритмы STL (for_each, find_if и т.д.)
    auto begin() const { return data.begin(); }
    auto end() const { return data.end(); }
};

template <typename T>
bool Collection<T>::add(std::unique_ptr<T> item) {
    if (item == nullptr) return false;
    data.push_back(std::move(item));      // vector сам расширяется при необходимости
    return true;
}

template <typename T>
bool Collection<T>::removeAt(int index) {
    if (index < 0 || static_cast<std::size_t>(index) >= data.size()) return false;
    data.erase(data.begin() + index);     // erase удаляет элемент и сдвигает остальные
    return true;
}

template <typename T>
T* Collection<T>::get(int index) const {
    if (index < 0 || static_cast<std::size_t>(index) >= data.size()) return nullptr;
    return data[static_cast<std::size_t>(index)].get();
}

template <typename T>
template <typename Predicate>
int Collection<T>::findIndex(Predicate pred) const {
    auto it = std::find_if(data.begin(), data.end(),
        [&pred](const std::unique_ptr<T>& item) { return pred(*item); });
    if (it == data.end()) return -1;
    return static_cast<int>(it - data.begin());
}

template <typename T>
int Collection<T>::getCount() const { return static_cast<int>(data.size()); }

template <typename T>
void Collection<T>::clear() { data.clear(); }

template <typename T>
void Collection<T>::swap(Collection& other) noexcept { data.swap(other.data); }

template <typename T>
void Collection<T>::print(std::ostream& out) const {
    if (data.empty()) {
        out << "(коллекция пуста)\n";
        return;
    }
    int number = 1;
    for (const auto& item : data) {
        out << number << ". " << *item << "\n";
        ++number;
    }
}

template <typename T, typename Predicate>
int printIf(const Collection<T>& list, Predicate pred, std::ostream& out) {
    int found = 0;
    for (int i = 0; i < list.getCount(); ++i) {
        const T& item = *list.get(i);
        if (pred(item)) {
            out << item << "\n";
            ++found;
        }
    }
    return found;
}
