#include "toys.h"

enum class PlayMode { Nearest, Favorite, InOrder };

class Cat {
    std::string name_;
    int position_;
    PlayMode mode_ = PlayMode::Nearest;
    std::string favorite_;
    std::size_t next_ = 0;

public:
    Cat(std::string name, int position) : name_(name), position_(position) {}

    void set_mode(PlayMode mode, std::string favorite = "") {
        mode_ = mode;
        favorite_ = favorite;
        next_ = 0;
    }

    void play(const std::vector<Toy>& available) {
        if (available.empty()) throw std::invalid_argument("Нет игрушек");
        std::size_t index = 0;
        switch (mode_) {
            case PlayMode::Nearest:
                index = std::min_element(available.begin(), available.end(),
                    [this](const Toy& a, const Toy& b) {
                        return std::abs(a.position - position_) <
                               std::abs(b.position - position_);
                    }) - available.begin();
                break;
            case PlayMode::Favorite: {
                auto it = std::find_if(available.begin(), available.end(),
                    [this](const Toy& toy) { return toy.name == favorite_; });
                if (it != available.end()) index = it - available.begin();
                break;
            }
            case PlayMode::InOrder:
                index = next_ % available.size();
                next_ = (index + 1) % available.size();
                break;
        }
        print_choice(name_, available[index]);
    }
};

int main() {
    Cat cat("Плюша", 4);
    cat.play(toys);
    cat.set_mode(PlayMode::Favorite, "Мышка");
    cat.play(toys);
    cat.set_mode(PlayMode::InOrder);
    for (int i = 0; i < 4; ++i) cat.play(toys);
}
