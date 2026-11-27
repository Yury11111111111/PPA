#pragma once

#include <algorithm>
#include <iostream>
#include <string>
#include <vector>

struct Dish {
    std::string name;
    int prepared_at;
    int expires_at;
    int taste;
};

inline std::vector<Dish> make_menu() {
    return {
        {"Паштет", 8, 13, 6},
        {"Индейка", 11, 20, 8},
        {"Лосось", 9, 18, 10},
        {"Вчерашний паштет", 1, 12, 10}
    };
}

inline void print_table(const std::string& cat, const std::vector<Dish>& dishes, int now) {
    std::cout << "Стол перед котиком " << cat << " (сейчас час " << now << "):\n";
    if (dishes.empty()) std::cout << "  Стол пуст.\n";
    for (const auto& dish : dishes) {
        std::cout << "  - " << dish.name
                  << ": приготовлено в " << dish.prepared_at
                  << ", годно до " << dish.expires_at
                  << ", вкус " << dish.taste;
        if (dish.expires_at <= now) std::cout << " [просрочено, убираем]";
        std::cout << '\n';
    }
}

inline void remove_expired(std::vector<Dish>& dishes, int now) {
    dishes.erase(std::remove_if(dishes.begin(), dishes.end(),
        [now](const Dish& dish) { return dish.expires_at <= now; }),
        dishes.end());
}

inline void eat_dish(const std::string& cat, std::vector<Dish>& dishes,
                     std::size_t index, int& now) {
    std::cout << cat << " скушал: " << dishes.at(index).name << '\n';
    dishes.erase(dishes.begin() + index);
    ++now;
    std::cout << "На еду ушёл 1 час. Сейчас час " << now << '\n';
    std::cout << "Осталось блюд: " << dishes.size() << '\n';
}
