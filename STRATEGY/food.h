#pragma once

#include <algorithm>
#include <iostream>
#include <optional>
#include <string>
#include <vector>

struct Dish {
    std::string name;
    int prepared_at;
    int expires_at;
    int taste;
    std::string ingredient;
    bool is_treat;
};

inline constexpr int meal_hours = 2;
inline constexpr int breakfast_hour = 9;
inline constexpr int lunch_hour = 13;
inline constexpr int dinner_hour = 19;

inline std::vector<Dish> make_menu() {
    return {
        {"Паштет", 7, 13, 6, "курица", false},
        {"Индейка", 9, 20, 8, "индейка", false},
        {"Лосось", 8, 18, 10, "рыба", true},
        {"Вчерашний паштет", 1, 8, 10, "курица", false}
    };
}

inline std::vector<Dish> make_lunch_menu(int now) {
    return {
        {"Свежая курица", now, now + 30, 8, "курица", false},
        {"Куриный паштет", now - 1, now + 20, 9, "курица", false},
        {"Индейка", now - 2, now + 30, 7, "индейка", false}
    };
}

inline std::vector<Dish> make_dinner_menu(int now) {
    return {
        {"Рыбное лакомство", now, now + 30, 10, "рыба", true},
        {"Куриное лакомство", now, now + 30, 9, "курица", true},
        {"Лакомство из индейки", now, now + 30, 8, "индейка", true},
        {"Обычный паштет", now, now + 30, 5, "курица", false}
    };
}

inline void print_table(const std::string& cat, const std::vector<Dish>& dishes, int now) {
    std::cout << "Стол перед " << cat << " (время: " << now << "):\n";
    if (dishes.empty()) std::cout << "  Пусто.\n";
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
    now += meal_hours;
    std::cout << "На еду ушло " << meal_hours << " часа. Время: " << now << '\n';
    std::cout << "Осталось блюд: " << dishes.size() << '\n';
}
