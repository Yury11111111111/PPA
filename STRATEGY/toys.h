#pragma once

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

struct Toy {
    std::string name;
    int position;
};

inline const std::vector<Toy> toys = {
    {"Мячик", 2}, {"Мышка", 8}, {"Бантик", 5}
};

inline void print_choice(const std::string& cat, const Toy& toy) {
    std::cout << cat << " выбирает: " << toy.name << '\n';
}
