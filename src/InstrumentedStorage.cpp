#include "InstrumentedStorage.h"

#include <utility>

#include "Errors.h"

namespace {
// RAII : la durée est enregistrée même si l'opération lève une exception.
class ScopedTimer {
public:
    explicit ScopedTimer(OperationMetric& metric)
        : metric_(metric), start_(std::chrono::steady_clock::now()) {}
    ~ScopedTimer() {
        ++metric_.count;
        metric_.total += std::chrono::steady_clock::now() - start_;
    }
    ScopedTimer(const ScopedTimer&) = delete;
    ScopedTimer& operator=(const ScopedTimer&) = delete;

private:
    OperationMetric& metric_;
    std::chrono::steady_clock::time_point start_;
};
}  // namespace

InstrumentedStorage::InstrumentedStorage(std::unique_ptr<IStorage> inner) : inner_(std::move(inner)) {
    if (!inner_) throw StorageError("le decorateur a besoin d'un stockage");
}

bool InstrumentedStorage::put(int id, const SensorData& data) {
    ScopedTimer timer(metrics_.put);
    return inner_->put(id, data);
}

std::optional<SensorData> InstrumentedStorage::get(int id) const {
    ScopedTimer timer(metrics_.get);
    return inner_->get(id);
}

bool InstrumentedStorage::erase(int id) {
    ScopedTimer timer(metrics_.erase);
    return inner_->erase(id);
}

Entries InstrumentedStorage::range(int low, int high) const {
    ScopedTimer timer(metrics_.range);
    return inner_->range(low, high);
}

void InstrumentedStorage::forEachOrdered(const Visitor& visit) const { inner_->forEachOrdered(visit); }
std::size_t InstrumentedStorage::size() const { return inner_->size(); }
void InstrumentedStorage::clear() { inner_->clear(); }
bool InstrumentedStorage::validate() const { return inner_->validate(); }
std::string InstrumentedStorage::name() const { return inner_->name(); }
Metrics InstrumentedStorage::metrics() const { return metrics_; }
