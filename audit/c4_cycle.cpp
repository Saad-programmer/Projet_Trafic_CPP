// C4 : cycle de propriété avec shared_ptr (fuite).
#include <cstring>
#include <iostream>
#include <memory>

struct BadNode {
    std::shared_ptr<BadNode> other;  // propriété dans les deux sens
};
struct GoodNode {
    std::shared_ptr<GoodNode> next;
    std::weak_ptr<GoodNode> previous;  // observe sans posséder
};

int main(int argc, char** argv) {
    const bool bad = argc > 1 && std::strcmp(argv[1], "bad") == 0;
    if (bad) {
        auto a = std::make_shared<BadNode>();
        auto b = std::make_shared<BadNode>();
        a->other = b;
        b->other = a;  // FAUX : les compteurs ne tombent jamais à 0
    } else {
        auto a = std::make_shared<GoodNode>();
        auto b = std::make_shared<GoodNode>();
        a->next = b;
        b->previous = a;
        std::cout << "compteur de a : " << a.use_count() << '\n';
    }
}
