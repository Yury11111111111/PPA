#include "food.h"
#include <utility>

enum class FoodMode { ExpiresSoonest, Freshest, Tastiest };

class Cat {
    std::string name_;
    FoodMode mode_;

public:
    Cat(std::string name, FoodMode mode)
        : name_(std::move(name)), mode_(mode) {
        std::cout << name_ << ": выбираю по стратегии «" << mode_name() << "»\n";
    }

    void set_mode(FoodMode mode) {
        mode_ = mode;
        std::cout << name_ << ": поменял стратегию на «" << mode_name() << "»\n";
    }

private:
    const char* mode_name() const {
        switch (mode_) {
            case FoodMode::ExpiresSoonest: return "раньше испортится";
            case FoodMode::Freshest: return "самое свежее";
            case FoodMode::Tastiest: return "самое вкусное";
        }
        return "неизвестная";
    }

public:

    void eat(std::vector<Dish>& dishes, int& now) {
        print_table(name_, dishes, now);
        remove_expired(dishes, now);
        if (dishes.empty()) {
            std::cout << name_ << ": есть нечего\n";
            return;
        }
        std::size_t index = 0;
        switch (mode_) {
            case FoodMode::ExpiresSoonest:
                index = std::min_element(dishes.begin(), dishes.end(),
                    [](const Dish& a, const Dish& b) {
                        return a.expires_at < b.expires_at;
                    }) - dishes.begin();
                break;
            case FoodMode::Freshest:
                index = std::max_element(dishes.begin(), dishes.end(),
                    [](const Dish& a, const Dish& b) {
                        return a.prepared_at < b.prepared_at;
                    }) - dishes.begin();
                break;
            case FoodMode::Tastiest:
                index = std::max_element(dishes.begin(), dishes.end(),
                    [](const Dish& a, const Dish& b) {
                        return a.taste < b.taste;
                    }) - dishes.begin();
                break;
        }
        eat_dish(name_, dishes, index, now);
    }
};

int main() {
    auto dishes = make_menu();
    int now = 12;
    Cat cat("Крошик", FoodMode::ExpiresSoonest);
    std::cout << "\n=== Завтрак: раньше испортится ===\n";
    cat.eat(dishes, now);
    cat.set_mode(FoodMode::Freshest);
    std::cout << "\n=== Обед: самое свежее ===\n";
    cat.eat(dishes, now);
    cat.set_mode(FoodMode::Tastiest);
    std::cout << "\n=== Ужин: самое вкусное ===\n";
    cat.eat(dishes, now);
    std::cout << "\n=== Ночью: еще один выбор на пустом столе ===\n";
    cat.eat(dishes, now);
    return 0;
}
