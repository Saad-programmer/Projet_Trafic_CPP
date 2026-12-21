#include <iostream>
#include <random>
#include <string>

#include "Errors.h"
#include "StorageFactory.h"

namespace {
struct EndOfInput {};

std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line)) throw EndOfInput{};
    return line;
}

// Redemande tant que la ligne n'est pas un entier complet.
int readInt(const std::string& prompt) {
    while (true) {
        const std::string text = readLine(prompt);
        try {
            std::size_t used = 0;
            const int value = std::stoi(text, &used);
            if (used == text.size()) return value;
        } catch (const std::logic_error&) {
        }
        std::cout << "  -> entrez un nombre entier.\n";
    }
}

double readDouble(const std::string& prompt) {
    while (true) {
        const std::string text = readLine(prompt);
        try {
            std::size_t used = 0;
            const double value = std::stod(text, &used);
            if (used == text.size()) return value;
        } catch (const std::logic_error&) {
        }
        std::cout << "  -> entrez un nombre.\n";
    }
}

void print(int id, const SensorData& d) {
    std::cout << "#" << id << " vitesse=" << d.speed << " km/h, debit=" << d.flow
              << " veh/h, occupation=" << d.occupancy << " %\n";
}

// Crée un moteur instrumenté et y recopie les données de l'ancien.
std::unique_ptr<StorageEngine> chooseEngine(const StorageEngine* old) {
    const int s = readInt("Strategie (1=tree 2=hash 3=hybrid) : ");
    const int a = readInt("Allocateur (1=standard 2=pool 3=monotonic) : ");
    if (s < 1 || s > 3 || a < 1 || a > 3) throw StorageError("choix inconnu");
    EngineConfig config{static_cast<StorageType>(s - 1), static_cast<AllocatorType>(a - 1), true, true};
    auto engine = StorageFactory::createEngine(config);
    if (old != nullptr) {
        old->forEachOrdered([&](int id, const SensorData& d) { engine->put(id, d); });
    }
    return engine;
}

void showMetrics(const StorageEngine& engine) {
    if (const auto m = engine.metrics()) {
        std::cout << "put   : " << m->put.count << " appels, " << m->put.averageNs() << " ns en moyenne\n"
                  << "get   : " << m->get.count << " appels, " << m->get.averageNs() << " ns\n"
                  << "erase : " << m->erase.count << " appels, " << m->erase.averageNs() << " ns\n"
                  << "range : " << m->range.count << " appels, " << m->range.averageNs() << " ns\n";
    }
    if (const auto r = engine.memoryReport()) {
        std::cout << "Conteneurs : " << r->container.allocations << " allocations, "
                  << r->container.deallocations << " liberations, " << r->container.bytesInUse
                  << " octets en cours\n"
                  << "Amont      : " << r->upstream.allocations << " allocations, "
                  << r->upstream.bytesInUse << " octets en cours\n";
    }
}

void execute(int choice, std::unique_ptr<StorageEngine>& engine) {
    switch (choice) {
        case 1: {
            const int id = readInt("Id : ");
            SensorData d;
            d.speed = readDouble("Vitesse (km/h) : ");
            d.flow = readDouble("Debit (veh/h) : ");
            d.occupancy = readDouble("Occupation (%) : ");
            std::cout << (engine->put(id, d) ? "Insere.\n" : "Remplace.\n");
            break;
        }
        case 2: {
            const int id = readInt("Id : ");
            if (const auto d = engine->get(id)) print(id, *d);
            else std::cout << "Cle absente.\n";
            break;
        }
        case 3:
            std::cout << (engine->erase(readInt("Id : ")) ? "Supprime.\n" : "Cle absente.\n");
            break;
        case 4: {
            const int low = readInt("Min : ");
            const int high = readInt("Max : ");
            for (const auto& [id, d] : engine->range(low, high)) print(id, d);
            break;
        }
        case 5: engine->forEachOrdered(print); break;
        case 6:
            engine->clear();
            std::cout << "Moteur vide.\n";
            break;
        case 7:
            std::cout << (engine->validate() ? "Invariants OK.\n" : "INCOHERENCE !\n");
            break;
        case 8: showMetrics(*engine); break;
        case 9: engine = chooseEngine(engine.get()); break;
        case 10: {
            std::mt19937 generator(7);
            std::uniform_real_distribution<double> percent(0.0, 100.0);
            for (int id = 1; id <= 20; ++id) {
                engine->put(id * 10, {percent(generator), percent(generator) * 20, percent(generator)});
            }
            std::cout << "20 capteurs de demonstration charges.\n";
            break;
        }
        default: std::cout << "Choix inconnu.\n";
    }
}
}  // namespace

int main() {
    auto engine = StorageFactory::createEngine({StorageType::Hybrid, AllocatorType::Standard, true, true});
    try {
        while (true) {
            std::cout << "\n=== Moteur trafic [" << engine->strategyName() << "] " << engine->size()
                      << " capteur(s) ===\n"
                      << "1.put 2.get 3.erase 4.range 5.liste ordonnee 6.clear\n"
                      << "7.validate 8.metriques 9.changer de moteur 10.demo 0.quitter\n";
            const int choice = readInt("Choix : ");
            if (choice == 0) break;
            try {
                execute(choice, engine);
            } catch (const StorageError& e) {
                std::cout << "Erreur : " << e.what() << '\n';
            }
        }
    } catch (const EndOfInput&) {
        std::cout << '\n';
    } catch (const std::exception& e) {
        std::cerr << "Erreur fatale : " << e.what() << '\n';
        return 1;
    }
    return 0;
}
