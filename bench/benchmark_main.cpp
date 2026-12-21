// Programme de mesure. À compiler en Release, SANS sanitizers.
//   benchmark perf   <n> <repetitions> <brut.csv>   temps de toutes les expériences
//   benchmark memory <n> <strategie> <allocateur>   une mesure mémoire (un processus)
#include <algorithm>
#include <chrono>
#include <fstream>
#include <iostream>
#include <map>
#include <memory_resource>
#include <random>
#include <string>
#include <unordered_map>
#include <vector>

#include "Errors.h"
#include "StorageFactory.h"

namespace {
constexpr int kQueries = 20;  // requêtes d'intervalle par mesure
constexpr int kNarrow = 10;   // intervalle étroit : 10 clés ; large : n/10 clés

const StorageType kStrategies[] = {StorageType::Tree, StorageType::Hash, StorageType::Hybrid};
const AllocatorType kAllocators[] = {AllocatorType::Standard, AllocatorType::Pool,
                                     AllocatorType::Monotonic};
const char* name(StorageType s) {
    return s == StorageType::Tree ? "tree" : s == StorageType::Hash ? "hash" : "hybrid";
}
const char* name(AllocatorType a) {
    return a == AllocatorType::Standard ? "standard" : a == AllocatorType::Pool ? "pool" : "monotonic";
}

SensorData sample(int id) { return {static_cast<double>(id % 300), 500.0, 30.0}; }

// Empêche le compilateur de supprimer un calcul dont on n'utiliserait pas le résultat.
volatile double g_sink = 0.0;

template <typename Action>
double measureMs(Action action) {
    const auto start = std::chrono::steady_clock::now();
    action();
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
}

void require(bool condition, const char* what) {
    if (!condition) throw std::runtime_error(std::string("resultat faux : ") + what);
}

// Jeux de données préparés HORS des zones chronométrées (graine fixe).
// Les clés présentes sont PAIRES (2, 4, ..., 2n). Les clés absentes sont les
// impaires voisines : réparties dans tout l'intervalle, sans cas favorable.
struct Dataset {
    std::vector<int> ascending, descending, shuffled, queries, missing, lows;
    explicit Dataset(int n) : ascending(static_cast<std::size_t>(n)) {
        for (int i = 0; i < n; ++i) ascending[static_cast<std::size_t>(i)] = 2 * (i + 1);
        descending.assign(ascending.rbegin(), ascending.rend());
        std::mt19937 generator(42);
        shuffled = ascending;
        std::shuffle(shuffled.begin(), shuffled.end(), generator);
        queries = ascending;
        std::shuffle(queries.begin(), queries.end(), generator);
        for (int key : queries) missing.push_back(key - 1);  // clés absentes
        std::uniform_int_distribution<int> low(1, n - n / 10);
        for (int i = 0; i < kQueries; ++i) lows.push_back(2 * low(generator));
    }
};

class Recorder {
public:
    explicit Recorder(const std::string& path) : file_(path) {
        if (!file_) throw std::runtime_error("impossible d'ecrire " + path);
        file_ << "experience,variante,strategie,taille,repetition,ms\n";
    }
    void add(const std::string& experiment, const std::string& variant, const std::string& strategy,
             int n, int repetition, double ms) {
        file_ << experiment << ',' << variant << ',' << strategy << ',' << n << ',' << repetition
              << ',' << ms << '\n';
    }

private:
    std::ofstream file_;
};

void insertAll(StorageEngine& engine, const std::vector<int>& keys) {
    for (int key : keys) engine.put(key, sample(key));
}

void engineExperiments(const Dataset& d, int n, int r, StorageType type, Recorder& out) {
    const std::string s = name(type);
    const std::size_t size = static_cast<std::size_t>(n);
    auto filled = [&](const EngineConfig& config) {
        auto engine = StorageFactory::createEngine(config);
        insertAll(*engine, d.shuffled);
        return engine;
    };
    const EngineConfig plain{type};

    // Insertion : trois ordres de clés.
    const std::pair<const char*, const std::vector<int>*> orders[] = {
        {"aleatoire", &d.shuffled}, {"croissant", &d.ascending}, {"decroissant", &d.descending}};
    for (const auto& [variant, keys] : orders) {
        auto engine = StorageFactory::createEngine(plain);
        out.add("insertion", variant, s, n, r, measureMs([&] { insertAll(*engine, *keys); }));
        require(engine->size() == size && engine->validate(), "insertion");
    }

    auto engine = filled(plain);
    // Recherche : succès puis échec.
    const std::pair<const char*, const std::vector<int>*> lookups[] = {{"succes", &d.queries},
                                                                      {"echec", &d.missing}};
    for (const auto& [variant, keys] : lookups) {
        std::size_t found = 0;
        out.add("recherche", variant, s, n, r, measureMs([&] {
            for (int key : *keys) {
                if (const auto value = engine->get(key)) {
                    ++found;
                    g_sink = value->speed;
                }
            }
        }));
        require(found == (keys == &d.queries ? size : 0), "recherche");
    }

    // Intervalles étroits et larges.
    const std::pair<const char*, int> widths[] = {{"etroit", kNarrow}, {"large", n / 10}};
    for (const auto& [variant, width] : widths) {
        std::size_t total = 0;
        out.add("intervalle", variant, s, n, r, measureMs([&] {
            // [low, low + 2*width - 1] contient exactement "width" clés paires.
            for (int low : d.lows) total += engine->range(low, low + 2 * width - 1).size();
        }));
        require(total == static_cast<std::size_t>(kQueries) * static_cast<std::size_t>(width), "intervalle");
    }

    // Suppression : ordre aléatoire puis séquentiel.
    const std::pair<const char*, const std::vector<int>*> erasures[] = {{"aleatoire", &d.queries},
                                                                       {"sequentiel", &d.ascending}};
    for (const auto& [variant, keys] : erasures) {
        auto victim = filled(plain);
        out.add("suppression", variant, s, n, r, measureMs([&] {
            for (int key : *keys) victim->erase(key);
        }));
        require(victim->size() == 0 && victim->validate(), "suppression");
    }

    // Coût du Decorator.
    for (bool decorated : {false, true}) {
        auto target = StorageFactory::createEngine({type, AllocatorType::Standard, decorated, false});
        const std::string variant = decorated ? "avec" : "sans";
        out.add("decorator_insertion", variant, s, n, r, measureMs([&] { insertAll(*target, d.shuffled); }));
        out.add("decorator_recherche", variant, s, n, r, measureMs([&] {
            for (int key : d.queries) g_sink = target->get(key)->speed;
        }));
    }

    // Allocateurs : insertion puis destruction complète du moteur.
    for (AllocatorType allocator : kAllocators) {
        std::unique_ptr<StorageEngine> target = StorageFactory::createEngine({type, allocator});
        out.add("allocateur_insertion", name(allocator), s, n, r,
                measureMs([&] { insertAll(*target, d.shuffled); }));
        // Rotation : supprimer la moitié puis réinsérer (réutilisation de la mémoire).
        out.add("allocateur_rotation", name(allocator), s, n, r, measureMs([&] {
            for (std::size_t i = 0; i < size / 2; ++i) target->erase(d.queries[i]);
            for (std::size_t i = 0; i < size / 2; ++i) target->put(d.queries[i], sample(d.queries[i]));
        }));
        out.add("allocateur_destruction", name(allocator), s, n, r, measureMs([&] { target.reset(); }));
    }
}

// Allocateur C++ classique (std::map) comparé à la version pmr du même conteneur.
template <typename Map>
double fillMs(Map& map, const std::vector<int>& keys) {
    return measureMs([&] {
        for (int key : keys) map.emplace(key, sample(key));
    });
}

// Remplit un conteneur neuf. Un premier remplissage non mesuré met le tas dans le
// même état avant chaque mesure (sinon le deuxième essai serait avantagé).
template <typename MakeMap>
double warmedFillMs(MakeMap makeMap, const std::vector<int>& keys) {
    {
        auto warmup = makeMap();
        fillMs(warmup, keys);
    }
    auto map = makeMap();
    return fillMs(map, keys);
}

void containerExperiments(const Dataset& d, int n, int r, Recorder& out) {
    auto* heap = std::pmr::new_delete_resource();
    out.add("std_vs_pmr", "std::allocator", "tree", n, r,
            warmedFillMs([] { return std::map<int, SensorData>(); }, d.shuffled));
    out.add("std_vs_pmr", "pmr new_delete", "tree", n, r,
            warmedFillMs([heap] { return std::pmr::map<int, SensorData>(heap); }, d.shuffled));
    out.add("std_vs_pmr", "std::allocator", "hash", n, r,
            warmedFillMs([] { return std::unordered_map<int, SensorData>(); }, d.shuffled));
    out.add("std_vs_pmr", "pmr new_delete", "hash", n, r,
            warmedFillMs([heap] { return std::pmr::unordered_map<int, SensorData>(heap); }, d.shuffled));
}

// Mémoire résidente du processus, en Kio (Linux uniquement, 0 ailleurs).
long residentKb() {
    std::ifstream status("/proc/self/status");
    std::string word;
    while (status >> word) {
        if (word == "VmRSS:") {
            long kb = 0;
            status >> kb;
            return kb;
        }
    }
    return 0;
}

void memoryExperiment(int n, StorageType type, AllocatorType allocator) {
    const Dataset d(n);
    const long before = residentKb();
    auto engine = StorageFactory::createEngine({type, allocator, false, true});
    insertAll(*engine, d.shuffled);
    const long after = residentKb();
    const MemoryReport full = *engine->memoryReport();
    for (int key : d.queries) engine->erase(key);
    const MemoryReport empty = *engine->memoryReport();
    // strategie,allocateur,taille,alloc,octets,alloc_amont,octets_amont,rss,desalloc,octets_apres,amont_apres
    std::cout << name(type) << ',' << name(allocator) << ',' << n << ','
              << full.container.allocations << ',' << full.container.bytesInUse << ','
              << full.upstream.allocations << ',' << full.upstream.bytesInUse << ',' << after - before
              << ',' << empty.container.deallocations << ',' << empty.container.bytesInUse << ','
              << empty.upstream.bytesInUse << '\n';
}
}  // namespace

int main(int argc, char* argv[]) {
    try {
        const std::string mode = argc > 1 ? argv[1] : "";
        if (mode == "perf" && argc == 5) {
            const int n = std::stoi(argv[2]);
            const int repetitions = std::stoi(argv[3]);
            require(n >= 100 && repetitions >= 1, "parametres (n >= 100, repetitions >= 1)");
            const Dataset d(n);
            Recorder out(argv[4]);
            for (int r = 1; r <= repetitions; ++r) {
                for (StorageType type : kStrategies) engineExperiments(d, n, r, type, out);
                containerExperiments(d, n, r, out);
                std::cout << "n=" << n << " repetition " << r << "/" << repetitions << std::endl;
            }
        } else if (mode == "memory" && argc == 5) {
            const int n = std::stoi(argv[2]);
            require(n >= 100, "n >= 100");
            for (StorageType s : kStrategies) {
                for (AllocatorType a : kAllocators) {
                    if (std::string(argv[3]) == name(s) && std::string(argv[4]) == name(a)) {
                        memoryExperiment(n, s, a);
                        return 0;
                    }
                }
            }
            require(false, "strategie ou allocateur inconnu");
        } else {
            std::cerr << "usage : benchmark perf <n> <repetitions> <brut.csv>\n"
                      << "        benchmark memory <n> <tree|hash|hybrid> <standard|pool|monotonic>\n";
            return 2;
        }
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
    return 0;
}
