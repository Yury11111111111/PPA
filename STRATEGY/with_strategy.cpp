#include "food.h"
#include <memory>
#include <stdexcept>
#include <utility>

class IFoodStrategy {
public:
    virtual ~IFoodStrategy() = default;
    virtual const char* name() const = 0;
    virtual std::optional<std::size_t> choose(const std::vector<Dish>& dishes, int now) = 0;
};

class UrgentFirst : public IFoodStrategy {
public:
    const char* name() const override { return "сначала срочное, иначе самое вкусное"; }
    std::optional<std::size_t> choose(const std::vector<Dish>& dishes, int now) override {
        std::size_t best = dishes.size();
        for (std::size_t i = 0; i < dishes.size(); ++i) {
            if (dishes[i].expires_at <= now + meal_hours &&
                (best == dishes.size() || dishes[i].expires_at < dishes[best].expires_at)) {
                best = i;
            }
        }
        if (best != dishes.size()) return best;
        return std::max_element(dishes.begin(), dishes.end(),
            [](const Dish& a, const Dish& b) { return a.taste < b.taste; }) - dishes.begin();
    }
};

class FreshAndVaried : public IFoodStrategy {
    std::vector<std::string> recent_;

public:
    const char* name() const override { return "свежее с разнообразием ингредиентов"; }
    std::optional<std::size_t> choose(const std::vector<Dish>& dishes, int) override {
        std::size_t best = dishes.size();
        for (std::size_t i = 0; i < dishes.size(); ++i) {
            if (std::find(recent_.begin(), recent_.end(), dishes[i].ingredient) == recent_.end() &&
                (best == dishes.size() || dishes[i].prepared_at > dishes[best].prepared_at)) {
                best = i;
            }
        }
        if (best == dishes.size()) {
            best = std::min_element(dishes.begin(), dishes.end(),
                [](const Dish& a, const Dish& b) { return a.expires_at < b.expires_at; })
                - dishes.begin();
        }
        recent_.push_back(dishes[best].ingredient);
        if (recent_.size() > 2) recent_.erase(recent_.begin());
        return best;
    }
};

class TreatLimited : public IFoodStrategy {
    int treats_in_row_ = 0;

public:
    const char* name() const override { return "вкусное с ограничением лакомств"; }
    std::optional<std::size_t> choose(const std::vector<Dish>& dishes, int) override {
        std::size_t best = dishes.size();
        for (std::size_t i = 0; i < dishes.size(); ++i) {
            if (treats_in_row_ >= 2 && dishes[i].is_treat) continue;
            if (best == dishes.size() || dishes[i].taste > dishes[best].taste) best = i;
        }
        if (best == dishes.size()) return std::nullopt;
        treats_in_row_ = dishes[best].is_treat ? treats_in_row_ + 1 : 0;
        return best;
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
        std::cout << name_ << (replacing ? ": поменял стратегию на " : ": выбираю по стратегии ")
                  << strategy_->name() << "\n";
    }

    void eat(std::vector<Dish>& dishes, int& now) {
        print_table(name_, dishes, now);
        remove_expired(dishes, now);
        if (dishes.empty()) {
            std::cout << name_ << ": есть нечего\n";
            return;
        }
        const auto index = strategy_->choose(dishes, now);
        if (!index) {
            std::cout << name_ << ": есть нечего\n";
            return;
        }
        eat_dish(name_, dishes, *index, now);
    }
};

int main() {
    auto dishes = make_menu();
    int now = breakfast_hour;

    std::cout << "\n=== Завтрак: ===\n";
    Cat cat("Крошик", std::make_unique<UrgentFirst>());
    cat.eat(dishes, now);

    now = std::max(now, lunch_hour);
    dishes = make_lunch_menu(now);
    std::cout << "\n=== Обед: ===\n";
    cat.set_strategy(std::make_unique<FreshAndVaried>());
    for (int i = 0; i < 3; ++i) cat.eat(dishes, now);

    now = std::max(now, dinner_hour);
    dishes = make_dinner_menu(now);
    std::cout << "\n=== Ужин: ===\n";
    cat.set_strategy(std::make_unique<TreatLimited>());
    for (int i = 0; i < 4; ++i) cat.eat(dishes, now);

    std::cout << "\n=== Ночью: (еды уже нет) ===\n";
    cat.eat(dishes, now);

    return 0;
}
