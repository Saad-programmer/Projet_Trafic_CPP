#pragma once
#include <memory>
#include <memory_resource>

#include "StorageEngine.h"

// Pattern Factory : la propriété de l'objet créé est explicite (unique_ptr).
namespace StorageFactory {
std::unique_ptr<IStorage> createStorage(StorageType type, std::pmr::memory_resource* resource);
std::unique_ptr<StorageEngine> createEngine(const EngineConfig& config);
}  // namespace StorageFactory
