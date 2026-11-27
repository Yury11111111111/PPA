#include "food.h"
#include <memory>
#include <stdexcept>
#include <utility>

class IFoodStrategy {
public:
    virtual ~IFoodStrategy() = default;
    virtual const char* name() const = 0;
    virtual std::size_t choose(const std::vector<Dish>& dishes) const = 0;
};

class ExpiresSoonest : public IFoodStrategy {
public:
    const char* name() const override { return "раньше испортится"; }
    std::size_t choose(const std::vector<Dish>& dishes) const override {
        return std::min_element(dishes.begin(), dishes.end(),
            [](const Dish& a, const Dish& b) {
                return a.expires_at < b.expires_at;
            }) - dishes.begin();
    }
};

class Freshest : public IFoodStrategy {
public:
    const char* name() const override { return "самое свежее"; }
    std::size_t choose(const std::vector<Dish>& dishes) const override {
        return std::max_element(dishes.begin(), dishes.end(),
            [](const Dish& a, const Dish& b) {
                return a.prepared_at < b.prepared_at;
            }) - dishes.begin();
    }
};

class Tastiest : public IFoodStrategy {
public:
    const char* name() const override { return "самое вкусное"; }
    std::size_t choose(const std::vector<Dish>& dishes) const override {
        return std::max_element(dishes.begin(), dishes.end(),
            [](const Dish& a, const Dish& b) {
                return a.taste < b.taste;
            }) - dishes.begin();
    }
};

class Cat {
    std::string name_;
    std::unique_ptr<IFoodStrategy> strategy_;

public:
    Cat(std::string name, std::unique_ptr<IFoodStrategy> strategy)
        : name_(std::move(name)) {
        set_strategy(std::move(strategy));
    }

    void set_strategy(std::unique_ptr<IFoodStrategy> strategy) {
        if (!strategy) throw std::invalid_argument("Нужна стратегия выбора еды");
        const bool replacing = static_cast<bool>(strategy_);
        strategy_ = std::move(strategy);
        std::cout << name_ << (replacing ? ": поменял стратегию на «" : ": выбираю по стратегии «")
                  << strategy_->name() << "»\n";
    }

    void eat(std::vector<Dish>& dishes, int& now) {
        print_table(name_, dishes, now);
        remove_expired(dishes, now);
        if (dishes.empty()) {
            std::cout << name_ << ": есть нечего\n";
            return;
        }
        const auto index = strategy_->choose(dishes);
        eat_dish(name_, dishes, index, now);
    }
};

int main() {
    auto dishes = make_menu();
    int now = 12;
    Cat cat("Крошик", std::make_unique<ExpiresSoonest>());
    std::cout << "\n=== Шаг 1: раньше испортится ===\n";
    cat.eat(dishes, now);
    cat.set_strategy(std::make_unique<Freshest>());
    std::cout << "\n=== Шаг 2: самое свежее ===\n";
    cat.eat(dishes, now);
    cat.set_strategy(std::make_unique<Tastiest>());
    std::cout << "\n=== Шаг 3: самое вкусное ===\n";
    cat.eat(dishes, now);
    std::cout << "\n=== Шаг 4: ещё один выбор на пустом столе ===\n";
    cat.eat(dishes, now);
    return 0;
}
