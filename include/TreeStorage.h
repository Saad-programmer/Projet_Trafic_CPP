#pragma once
#include <map>
#include <memory_resource>

#include "IStorage.h"

// std::map : arbre équilibré, O(log n), toujours trié.
class TreeStorage : public IStorage {
public:
    explicit TreeStorage(std::pmr::memory_resource* resource = std::pmr::get_default_resource());

    bool put(int id, const SensorData& data) override;
    std::optional<SensorData> get(int id) const override;
    bool erase(int id) override;
    Entries range(int low, int high) const override;
    void forEachOrdered(const Visitor& visit) const override;
    std::size_t size() const override;
    void clear() override;
    bool validate() const override;
    std::string name() const override;

private:
    std::pmr::map<int, SensorData> data_;
};
