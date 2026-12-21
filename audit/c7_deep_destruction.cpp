// C7 : destruction récursive d'une structure profonde (débordement de pile).
#include <cstring>
#include <iostream>
#include <memory>

struct Node {
    std::unique_ptr<Node> next;  // détruire un nœud détruit le suivant : récursion
};

struct List {
    std::unique_ptr<Node> head;
    bool iterative = true;
    void push() {
        auto node = std::make_unique<Node>();
        node->next = std::move(head);
        head = std::move(node);
    }
    ~List() {
        if (!iterative) return;  // laisse la destruction récursive se produire
        while (head) head = std::move(head->next);  // un nœud à la fois
    }
};

int main(int argc, char** argv) {
    const bool bad = argc > 1 && std::strcmp(argv[1], "bad") == 0;
    {
        List list;
        list.iterative = !bad;
        for (int i = 0; i < 1000000; ++i) list.push();
    }
    std::cout << "liste detruite\n";
}
