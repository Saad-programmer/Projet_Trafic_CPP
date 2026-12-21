// C2 : itérateur d'unordered_map invalidé par rehash.
// AddressSanitizer ne le voit pas : compiler avec -D_GLIBCXX_DEBUG.
// Remarque : ce mode de g++ 13 détecte le rehash provoqué par des insertions,
// pas un appel direct à rehash().
#include <cstring>
#include <iostream>
#include <unordered_map>

int main(int argc, char** argv) {
    const bool bad = argc > 1 && std::strcmp(argv[1], "bad") == 0;
    std::unordered_map<int, double> speeds{{1, 50.0}};
    auto it = speeds.find(1);
    const double* address = &it->second;
    const auto buckets = speeds.bucket_count();
    for (int id = 2; id <= 200; ++id) speeds.emplace(id, id);  // provoque des rehash
    std::cout << "rehash effectue : " << (speeds.bucket_count() != buckets) << std::endl;
    if (bad) {
        std::cout << it->second << '\n';  // FAUX : itérateur invalide
    } else {
        it = speeds.find(1);  // redemander l'itérateur
        std::cout << it->second << " adresse inchangee : " << (address == &it->second) << '\n';
    }
}
