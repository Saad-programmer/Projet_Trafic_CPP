#include <cmath>
#include <iostream>
#include <limits>
#include <map>
#include <new>
#include <random>
#include <string>

#include "Errors.h"
#include "FailingResource.h"
#include "HybridStorage.h"
#include "StorageFactory.h"

int checks = 0;
int failures = 0;

#define CHECK(condition)                                                        \
    do {                                                                        \
        ++checks;                                                               \
        if (!(condition)) {                                                     \
            ++failures;                                                         \
            std::cerr << "  ECHEC ligne " << __LINE__ << " : " #condition "\n"; \
        }                                                                       \
    } while (false)

#define CHECK_THROWS(expression, Type) \
    do {                               \
        bool thrown = false;           \
        try {                          \
            expression;                \
        } catch (const Type&) {        \
            thrown = true;             \
        }                              \
        CHECK(thrown);                 \
    } while (false)

SensorData data(double speed) { return {speed, 100.0, 10.0}; }

void testEmpty(StorageEngine& e) {
    CHECK(e.size() == 0);
    CHECK(!e.get(1));
    CHECK(!e.erase(1));
    CHECK(e.range(1, 100).empty());
    e.clear();
    CHECK(e.validate());
}

void testPutGetErase(StorageEngine& e) {
    CHECK(e.put(5, data(50)));  // nouvelle clé
    CHECK(e.validate());
    CHECK(!e.put(5, data(70)));  // remplacement
    CHECK(e.validate());
    CHECK(e.size() == 1);
    CHECK(e.get(5) && e.get(5)->speed == 70);
    CHECK(e.erase(5));
    CHECK(e.validate());
    CHECK(!e.erase(5));
    CHECK(!e.get(5));
}

void testRangeAndOrder(StorageEngine& e) {
    for (int id : {50, 10, 40, 20, 30}) e.put(id, data(id));
    const Entries r = e.range(20, 40);  // bornes incluses
    CHECK(r.size() == 3 && r[0].first == 20 && r[1].first == 30 && r[2].first == 40);
    CHECK(e.range(21, 29).empty());
    CHECK(e.range(30, 30).size() == 1);
    CHECK_THROWS(e.range(40, 20), StorageError);
    int previous = 0;
    int count = 0;
    e.forEachOrdered([&](int id, const SensorData& d) {
        CHECK(id > previous && d.speed == id);
        previous = id;
        ++count;
    });
    CHECK(count == 5);
    e.clear();
    CHECK(e.size() == 0 && e.validate());
    CHECK(e.put(1, data(1)));  // réutilisable après clear
}

void testInvalidData(StorageEngine& e) {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    e.put(1, data(10));
    CHECK_THROWS(e.put(0, data(1)), StorageError);
    CHECK_THROWS(e.put(-4, data(1)), StorageError);
    CHECK_THROWS(e.put(1, {-1, 0, 0}), StorageError);
    CHECK_THROWS(e.put(1, {301, 0, 0}), StorageError);
    CHECK_THROWS(e.put(1, {0, 20001, 0}), StorageError);
    CHECK_THROWS(e.put(1, {0, 0, 101}), StorageError);
    CHECK_THROWS(e.put(1, {nan, 0, 0}), StorageError);
    CHECK(e.size() == 1 && e.get(1)->speed == 10);  // rien n'a changé
    CHECK(e.put(2, {300, 20000, 100}));              // bornes acceptées
    CHECK(e.put(3, {0, 0, 0}));
}

// Même suite d'opérations aléatoires comparée à un std::map de référence.
void testRandom(StorageEngine& e) {
    std::map<int, SensorData> reference;
    std::mt19937 generator(2026);
    std::uniform_int_distribution<int> key(1, 200);
    std::uniform_int_distribution<int> action(0, 2);
    bool same = true;
    for (int step = 0; step < 5000; ++step) {
        const int id = key(generator);
        const SensorData d = data(step % 300);
        if (action(generator) < 2) {
            same = same && e.put(id, d) == reference.insert_or_assign(id, d).second;
        } else {
            same = same && e.erase(id) == (reference.erase(id) == 1);
        }
        same = same && e.size() == reference.size() && e.validate();
    }
    CHECK(same);
    CHECK(e.range(1, 200) == Entries(reference.begin(), reference.end()));
}

// Chaque test fonctionnel : 3 stratégies x 3 allocateurs, avec et sans options.
void forAllEngines(void (*test)(StorageEngine&)) {
    for (auto s : {StorageType::Tree, StorageType::Hash, StorageType::Hybrid}) {
        for (auto a : {AllocatorType::Standard, AllocatorType::Pool, AllocatorType::Monotonic}) {
            for (bool options : {false, true}) {
                auto engine = StorageFactory::createEngine({s, a, options, options});
                test(*engine);
            }
        }
    }
}

// Injection d'exceptions : on fait échouer la 1re, puis la 2e allocation, etc.
void testStrongGuarantee(StorageType type) {
    FailingResource memory;
    int injected = 0;
    {
        auto storage = StorageFactory::createStorage(type, &memory);
        for (int id = 1; id <= 200; ++id) {
            for (long budget = 0;; ++budget) {
                memory.allow(budget);
                const std::size_t before = storage->size();
                const long blocks = memory.liveBlocks();
                try {
                    storage->put(id, data(id % 300));
                    break;  // l'insertion a fini par réussir
                } catch (const std::bad_alloc&) {
                    ++injected;
                    memory.allow(-1);
                    CHECK(storage->size() == before);
                    CHECK(!storage->get(id));
                    CHECK(storage->validate());
                    // Le nœud inséré puis annulé est rendu. Seul le premier tableau
                    // de buckets d'une table de hachage peut rester (+1 bloc).
                    CHECK(memory.liveBlocks() == blocks ||
                          (before == 0 && memory.liveBlocks() == blocks + 1));
                }
            }
        }
        memory.allow(-1);
        CHECK(storage->size() == 200 && storage->validate());
        CHECK(storage->range(1, 200).size() == 200);
    }
    CHECK(injected >= 200);
    CHECK(memory.liveBlocks() == 0);  // tout est rendu à la destruction
}

// Un remplacement n'alloue rien : il réussit même sans mémoire disponible.
void testReplaceWithoutMemory() {
    FailingResource memory;
    HybridStorage storage(&memory);
    storage.put(1, data(1));
    memory.allow(0);
    CHECK(!storage.put(1, data(2)));
    CHECK(storage.get(1)->speed == 2 && storage.range(1, 1)[0].second.speed == 2);
    CHECK_THROWS(storage.put(2, data(2)), std::bad_alloc);
    CHECK(storage.size() == 1 && storage.validate());
}

// Les adresses restent valides après de nombreux rehash.
void testHybridAfterRehash() {
    HybridStorage storage;
    for (int id = 1; id <= 50000; ++id) storage.put(id, data(id % 300));
    CHECK(storage.validate());
    for (int id = 1; id <= 50000; id += 2) storage.erase(id);
    CHECK(storage.size() == 25000 && storage.validate());
}

void testMetricsAndMemory() {
    auto engine = StorageFactory::createEngine({StorageType::Hybrid, AllocatorType::Standard, true, true});
    engine->put(1, data(1));
    engine->put(2, data(2));
    engine->get(1);
    engine->get(99);
    engine->erase(2);
    engine->range(1, 2);
    const auto m = engine->metrics();
    CHECK(m && m->put.count == 2 && m->get.count == 2 && m->erase.count == 1 && m->range.count == 1);
    auto r = engine->memoryReport();
    CHECK(r && r->container.allocations > 0 && r->container.deallocations > 0);
    engine->clear();
    r = engine->memoryReport();
    CHECK(r->container.bytesInUse == 0 && r->upstream.bytesInUse == 0);

    auto plain = StorageFactory::createEngine({});
    CHECK(!plain->metrics() && !plain->memoryReport());
}

void run(const std::string& name, const std::function<void()>& test) {
    const int before = failures;
    try {
        test();
    } catch (const std::exception& e) {
        ++failures;
        std::cerr << "  Exception inattendue : " << e.what() << '\n';
    }
    std::cout << (failures == before ? "[ OK ] " : "[FAIL] ") << name << '\n';
}

int main() {
    run("moteur vide", [] { forAllEngines(testEmpty); });
    run("insertion, mise a jour, suppression", [] { forAllEngines(testPutGetErase); });
    run("intervalles et ordre", [] { forAllEngines(testRangeAndOrder); });
    run("donnees invalides", [] { forAllEngines(testInvalidData); });
    run("operations aleatoires + invariants", [] { forAllEngines(testRandom); });
    run("injection d'exceptions (tree)", [] { testStrongGuarantee(StorageType::Tree); });
    run("injection d'exceptions (hash)", [] { testStrongGuarantee(StorageType::Hash); });
    run("injection d'exceptions (hybrid)", [] { testStrongGuarantee(StorageType::Hybrid); });
    run("remplacement sans memoire", testReplaceWithoutMemory);
    run("hybride apres rehash", testHybridAfterRehash);
    run("metriques et memoire", testMetricsAndMemory);
    std::cout << checks << " verifications, " << failures << " echec(s)\n";
    return failures == 0 ? 0 : 1;
}
