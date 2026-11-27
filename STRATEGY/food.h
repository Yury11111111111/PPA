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

inline void remove_expired(std::vector<Dish>& dishes, int now) {
    dishes.erase(std::remove_if(dishes.begin(), dishes.end(),
        [now](const Dish& dish) { return dish.expires_at <= now; }),
        dishes.end());
}

inline void eat_dish(const std::string& cat, std::vector<Dish>& dishes,
                     std::size_t index) {
    std::cout << cat << " скушала: " << dishes.at(index).name << '\n';
    dishes.erase(dishes.begin() + index);
    std::cout << "Осталось блюд: " << dishes.size() << '\n';
}
