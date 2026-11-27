#include "toys.h"
#include <memory>
#include <utility>

class IPlayStrategy {
public:
    virtual ~IPlayStrategy() = default;
    virtual std::size_t choose(const std::vector<Toy>& available, int position) = 0;
};

class NearestToy : public IPlayStrategy {
public:
    std::size_t choose(const std::vector<Toy>& available, int position) override {
        return std::min_element(available.begin(), available.end(),
            [position](const Toy& a, const Toy& b) {
                return std::abs(a.position - position) < std::abs(b.position - position);
            }) - available.begin();
    }
};

class FavoriteToy : public IPlayStrategy {
    std::string favorite_;

public:
    explicit FavoriteToy(std::string favorite) : favorite_(std::move(favorite)) {}

    std::size_t choose(const std::vector<Toy>& available, int) override {
        auto it = std::find_if(available.begin(), available.end(),
            [this](const Toy& toy) { return toy.name == favorite_; });
        return it == available.end() ? 0 : it - available.begin();
    }
};

class ToysInOrder : public IPlayStrategy {
    std::size_t next_ = 0;

public:
    std::size_t choose(const std::vector<Toy>& available, int) override {
        const std::size_t index = next_ % available.size();
        next_ = (index + 1) % available.size();
        return index;
    }
};

class Cat {
    std::string name_;
    int position_;
    std::unique_ptr<IPlayStrategy> strategy_;

public:
    Cat(std::string name, int position, std::unique_ptr<IPlayStrategy> strategy)
        : name_(std::move(name)), position_(position) {
        set_strategy(std::move(strategy));
    }

    void set_strategy(std::unique_ptr<IPlayStrategy> strategy) {
        if (!strategy) throw std::invalid_argument("Нужна стратегия игры");
        strategy_ = std::move(strategy);
    }

    void play(const std::vector<Toy>& available) {
        if (available.empty()) throw std::invalid_argument("Нет игрушек");
        const auto index = strategy_->choose(available, position_);
        print_choice(name_, available.at(index));
    }
};

int main() {
    Cat cat("Плюша", 4, std::make_unique<NearestToy>());
    cat.play(toys);
    cat.set_strategy(std::make_unique<FavoriteToy>("Мышка"));
    cat.play(toys);
    cat.set_strategy(std::make_unique<ToysInOrder>());
    for (int i = 0; i < 4; ++i) cat.play(toys);
}
