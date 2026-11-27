#include "food.h"
#include <utility>

enum class FoodMode {
    /*
        среди блюд, которые испортятся к следующему приему пищи (now + meal_hours), выбирает самое срочное.
        Если срочных блюд нет, выбирает самое вкусное
    */
    ExpiresSoonest,
    /*
        выбирает самое свежее среди ингредиентов, которых не было в последних двух выборах этого режима.
        Если все ингредиенты недавно встречались, выбирает блюдо с ближайшим сроком годности.
        История хранится внутри стратегии.
    */
    Freshest,
    /*
        выбирает максимальную оценку вкуса, но после двух лакомств подряд выбирает только обычное блюдо.
        Если обычных блюд нет, отказывается от выбора.
        Обычная еда сбрасывает счетчик.
    */
    Tastiest
};

class Cat {
    std::string name_;
    FoodMode mode_;
    std::vector<std::string> recent_;
    int treats_in_row_ = 0;

public:
    Cat(std::string name, FoodMode mode)
        : name_(std::move(name)), mode_(mode) {
        std::cout << name_ << ": выбираю по стратегии " << mode_name() << "\n";
    }

    void set_mode(FoodMode mode) {
        mode_ = mode;
        recent_.clear();
        treats_in_row_ = 0;
        std::cout << name_ << ": поменял стратегию на " << mode_name() << "\n";
    }

private:
    std::optional<std::size_t> choose(const std::vector<Dish>& dishes, int now) {
        switch (mode_) {
            case FoodMode::ExpiresSoonest: {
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
            case FoodMode::Freshest: {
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
            case FoodMode::Tastiest: {
                std::size_t best = dishes.size();
                for (std::size_t i = 0; i < dishes.size(); ++i) {
                    if (treats_in_row_ >= 2 && dishes[i].is_treat) continue;
                    if (best == dishes.size() || dishes[i].taste > dishes[best].taste) best = i;
                }
                if (best == dishes.size()) return std::nullopt;
                treats_in_row_ = dishes[best].is_treat ? treats_in_row_ + 1 : 0;
                return best;
            }
        }
        return std::nullopt;
    }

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
        const auto index = choose(dishes, now);
        if (!index) {
            std::cout << name_ << ": есть нечего\n";
            return;
        }
        eat_dish(name_, dishes, *index, now);
    }
};

int main() {
    auto dishes = make_menu();
    int now = 9;

    std::cout << "\n=== Завтрак: ===\n";
    Cat cat("Крошик", FoodMode::ExpiresSoonest);
    cat.eat(dishes, now);

    dishes = make_lunch_menu(now);
    std::cout << "\n=== Обед: ===\n";
    cat.set_mode(FoodMode::Freshest);
    for (int i = 0; i < 3; ++i) cat.eat(dishes, now);

    dishes = make_dinner_menu(now);
    std::cout << "\n=== Ужин: ===\n";
    cat.set_mode(FoodMode::Tastiest);
    for (int i = 0; i < 4; ++i) cat.eat(dishes, now);

    std::cout << "\n=== Ночью: (еды уже нет) ===\n";
    cat.eat(dishes, now);

    return 0;
}
