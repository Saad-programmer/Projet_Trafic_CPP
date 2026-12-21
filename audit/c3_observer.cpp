// C3 : pointeur observateur utilisé après destruction de son objet.
#include <cstring>
#include <iostream>
#include <memory>

int main(int argc, char** argv) {
    const bool bad = argc > 1 && std::strcmp(argv[1], "bad") == 0;
    if (bad) {
        auto owner = std::make_unique<double>(88.0);
        const double* observer = owner.get();
        owner.reset();
        std::cout << *observer << '\n';  // FAUX : pointeur pendant
    } else {
        auto owner = std::make_shared<double>(88.0);
        std::weak_ptr<double> observer = owner;
        owner.reset();
        if (auto value = observer.lock()) std::cout << *value << '\n';
        else std::cout << "objet detruit, aucun acces\n";
    }
}
