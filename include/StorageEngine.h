#pragma once
#include <memory>
#include <memory_resource>
#include <optional>

#include "CountingResource.h"
#include "IStorage.h"
#include "InstrumentedStorage.h"

enum class StorageType { Tree, Hash, Hybrid };
enum class AllocatorType { Standard, Pool, Monotonic };

struct EngineConfig {
    StorageType strategy = StorageType::Hybrid;
    AllocatorType allocator = AllocatorType::Standard;
    bool instrumented = false;  // ajoute le Decorator
    bool countMemory = false;   // ajoute les compteurs d'allocations
};

struct MemoryReport {
    MemoryStats container;  // ce que les conteneurs demandent
    MemoryStats upstream;   // ce qui est réellement demandé à new/delete
};

// Pattern Facade : API unique du moteur. Il possède aussi la mémoire utilisée.
class StorageEngine {
public:
    explicit StorageEngine(const EngineConfig& config = {});

    // Politique : ni copie ni déplacement (les conteneurs pointent vers les
    // ressources membres). On transmet un moteur avec std::unique_ptr.
    StorageEngine(const StorageEngine&) = delete;
    StorageEngine& operator=(const StorageEngine&) = delete;

    bool put(int id, const SensorData& data);
    std::optional<SensorData> get(int id) const;
    bool erase(int id);
    Entries range(int low, int high) const;
    void forEachOrdered(const IStorage::Visitor& visit) const;
    std::size_t size() const;
    void clear();
    bool validate() const;

    std::string strategyName() const;
    EngineConfig config() const;
    std::optional<Metrics> metrics() const;             // F08
    std::optional<MemoryReport> memoryReport() const;  // F08

private:
    EngineConfig config_;
    // L'ORDRE DE DÉCLARATION EST ESSENTIEL (cas C5) : les membres sont détruits
    // dans l'ordre inverse, donc storage_ disparaît avant ses ressources.
    CountingResource upstreamCounter_;
    std::unique_ptr<std::pmr::memory_resource> pool_;  // vide en mode Standard
    CountingResource containerCounter_;
    std::unique_ptr<IStorage> storage_;
    const InstrumentedStorage* decorator_ = nullptr;  // observateur de storage_
};
