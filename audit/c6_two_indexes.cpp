// C6 : exception entre les insertions dans deux index.
// Ce n'est pas une erreur mémoire : le programme vérifie l'invariant.
#include <cstring>
#include <iostream>
#include <map>
#include <stdexcept>
#include <unordered_map>

std::unordered_map<int, double> primary;
std::map<int, const double*> ordered;

void secondStepFails() { throw std::runtime_error("panne simulee"); }

void insertBad(int id, double value) {
    primary.emplace(id, value);
    secondStepFails();  // FAUX : primary est déjà modifié
    ordered.emplace(id, &primary.at(id));
}

void insertFixed(int id, double value) {
    const auto inserted = primary.emplace(id, value).first;
    try {
        secondStepFails();
        ordered.emplace(id, &inserted->second);
    } catch (...) {
        primary.erase(inserted);  // rollback
        throw;
    }
}

int main(int argc, char** argv) {
    const bool bad = argc > 1 && std::strcmp(argv[1], "bad") == 0;
    try {
        if (bad) insertBad(1, 50.0);
        else insertFixed(1, 50.0);
    } catch (const std::exception& e) {
        std::cout << "exception : " << e.what() << '\n';
    }
    const bool consistent = primary.size() == ordered.size();
    std::cout << "index hache=" << primary.size() << " index ordonne=" << ordered.size()
              << (consistent ? " (coherent)\n" : " (INCOHERENT)\n");
    return consistent ? 0 : 1;
}
