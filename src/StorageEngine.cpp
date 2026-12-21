#include "StorageEngine.h"

#include <utility>

#include "StorageFactory.h"

namespace {
std::unique_ptr<std::pmr::memory_resource> makePool(AllocatorType type,
                                                    std::pmr::memory_resource* upstream) {
    switch (type) {
        case AllocatorType::Pool:
            return std::make_unique<std::pmr::unsynchronized_pool_resource>(upstream);
        case AllocatorType::Monotonic:
            return std::make_unique<std::pmr::monotonic_buffer_resource>(upstream);
        case AllocatorType::Standard:
            break;
    }
    return nullptr;
}
}  // namespace

StorageEngine::StorageEngine(const EngineConfig& config)
    : config_(config),
      upstreamCounter_(std::pmr::new_delete_resource()),
      pool_(makePool(config.allocator, config.countMemory
                                           ? static_cast<std::pmr::memory_resource*>(&upstreamCounter_)
                                           : std::pmr::new_delete_resource())),
      containerCounter_(pool_ ? pool_.get() : &upstreamCounter_) {
    // Sans comptage, les conteneurs parlent directement à la ressource :
    // les mesures de performance ne sont pas faussées.
    std::pmr::memory_resource* resource = pool_ ? pool_.get() : std::pmr::new_delete_resource();
    if (config.countMemory) resource = &containerCounter_;

    storage_ = StorageFactory::createStorage(config.strategy, resource);
    if (config.instrumented) {
        auto decorator = std::make_unique<InstrumentedStorage>(std::move(storage_));
        decorator_ = decorator.get();
        storage_ = std::move(decorator);
    }
}

bool StorageEngine::put(int id, const SensorData& data) { return storage_->put(id, data); }
std::optional<SensorData> StorageEngine::get(int id) const { return storage_->get(id); }
bool StorageEngine::erase(int id) { return storage_->erase(id); }
Entries StorageEngine::range(int low, int high) const { return storage_->range(low, high); }
void StorageEngine::forEachOrdered(const IStorage::Visitor& visit) const { storage_->forEachOrdered(visit); }
std::size_t StorageEngine::size() const { return storage_->size(); }
void StorageEngine::clear() { storage_->clear(); }
bool StorageEngine::validate() const { return storage_->validate(); }
std::string StorageEngine::strategyName() const { return storage_->name(); }
EngineConfig StorageEngine::config() const { return config_; }

std::optional<Metrics> StorageEngine::metrics() const {
    if (decorator_ == nullptr) return std::nullopt;
    return decorator_->metrics();
}

std::optional<MemoryReport> StorageEngine::memoryReport() const {
    if (!config_.countMemory) return std::nullopt;
    return MemoryReport{containerCounter_.stats(), upstreamCounter_.stats()};
}
