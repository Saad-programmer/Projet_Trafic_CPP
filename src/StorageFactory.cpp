#include "StorageFactory.h"

#include "Errors.h"
#include "HashStorage.h"
#include "HybridStorage.h"
#include "TreeStorage.h"

namespace StorageFactory {

std::unique_ptr<IStorage> createStorage(StorageType type, std::pmr::memory_resource* resource) {
    switch (type) {
        case StorageType::Tree:   return std::make_unique<TreeStorage>(resource);
        case StorageType::Hash:   return std::make_unique<HashStorage>(resource);
        case StorageType::Hybrid: return std::make_unique<HybridStorage>(resource);
    }
    throw StorageError("strategie inconnue");
}

std::unique_ptr<StorageEngine> createEngine(const EngineConfig& config) {
    return std::make_unique<StorageEngine>(config);
}

}  // namespace StorageFactory
