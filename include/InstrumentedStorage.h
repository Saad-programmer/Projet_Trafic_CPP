#pragma once
#include <chrono>
#include <memory>

#include "IStorage.h"

struct OperationMetric {
    std::size_t count = 0;
    std::chrono::nanoseconds total{0};

    double averageNs() const {
        return count == 0 ? 0.0 : static_cast<double>(total.count()) / static_cast<double>(count);
    }
};

struct Metrics {
    OperationMetric put, get, erase, range;
};

// Pattern Decorator : compte et chronomètre sans modifier la logique métier.
class InstrumentedStorage : public IStorage {
public:
    explicit InstrumentedStorage(std::unique_ptr<IStorage> inner);

    bool put(int id, const SensorData& data) override;
    std::optional<SensorData> get(int id) const override;
    bool erase(int id) override;
    Entries range(int low, int high) const override;
    void forEachOrdered(const Visitor& visit) const override;
    std::size_t size() const override;
    void clear() override;
    bool validate() const override;
    std::string name() const override;

    Metrics metrics() const;

private:
    std::unique_ptr<IStorage> inner_;
    mutable Metrics metrics_;
};
