#pragma once
#include <memory_resource>
#include <unordered_map>

#include "IStorage.h"

// std::unordered_map : table de hachage, O(1) en moyenne, sans ordre.
class HashStorage : public IStorage {
public:
    explicit HashStorage(std::pmr::memory_resource* resource = std::pmr::get_default_resource());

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
    std::pmr::unordered_map<int, SensorData> data_;
};
