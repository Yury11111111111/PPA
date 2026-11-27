#include "food.h"
#include <utility>

enum class FoodMode { ExpiresSoonest, Freshest, Tastiest };

class Cat {
    std::string name_;
    FoodMode mode_;

public:
    Cat(std::string name, FoodMode mode)
        : name_(std::move(name)), mode_(mode) {}

    void set_mode(FoodMode mode) { mode_ = mode; }

    void eat(std::vector<Dish>& dishes, int now) {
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
        eat_dish(name_, dishes, index);
    }
};

int main() {
    auto dishes = make_menu();
    const int now = 12;
    Cat cat("Крошик", FoodMode::ExpiresSoonest);
    std::cout << "Выбор: раньше испортится\n";
    cat.eat(dishes, now);
    cat.set_mode(FoodMode::Freshest);
    std::cout << "Выбор: самое свежее\n";
    cat.eat(dishes, now);
    cat.set_mode(FoodMode::Tastiest);
    std::cout << "Выбор: самое вкусное\n";
    cat.eat(dishes, now);
    cat.eat(dishes, now);
    return 0;
}
