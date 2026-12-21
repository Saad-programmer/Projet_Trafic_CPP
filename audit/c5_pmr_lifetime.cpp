// C5 : ressource std::pmr détruite avant le conteneur.
#include <cstring>
#include <iostream>
#include <map>
#include <memory>
#include <memory_resource>

int main(int argc, char** argv) {
    const bool bad = argc > 1 && std::strcmp(argv[1], "bad") == 0;
    if (bad) {
        auto pool = std::make_unique<std::pmr::unsynchronized_pool_resource>();
        std::pmr::map<int, double> speeds(pool.get());
        speeds[1] = 50.0;
        pool.reset();  // FAUX : le conteneur utilise encore la mémoire du pool
        std::cout << speeds.at(1) << '\n';
    } else {
        // Déclarée avant, la ressource est détruite APRÈS le conteneur.
        std::pmr::unsynchronized_pool_resource pool;
        std::pmr::map<int, double> speeds(&pool);
        speeds[1] = 50.0;
        std::cout << speeds.at(1) << '\n';
    }
}
