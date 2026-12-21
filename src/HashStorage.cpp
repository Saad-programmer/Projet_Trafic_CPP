#include "HashStorage.h"

#include <algorithm>

namespace {
void sortByKey(Entries& entries) {
    std::sort(entries.begin(), entries.end(),
              [](const Entry& a, const Entry& b) { return a.first < b.first; });
}
}  // namespace

HashStorage::HashStorage(std::pmr::memory_resource* resource) : data_(resource) {}

bool HashStorage::put(int id, const SensorData& data) {
    checkKey(id);
    checkData(data);
    return data_.insert_or_assign(id, data).second;
}

std::optional<SensorData> HashStorage::get(int id) const {
    const auto it = data_.find(id);
    if (it == data_.end()) return std::nullopt;
    return it->second;
}

bool HashStorage::erase(int id) { return data_.erase(id) == 1; }

Entries HashStorage::range(int low, int high) const {
    checkRange(low, high);
    Entries result;
    for (const auto& [id, data] : data_) {  // O(n) : aucun ordre à exploiter
        if (id >= low && id <= high) result.emplace_back(id, data);
    }
    sortByKey(result);
    return result;
}

void HashStorage::forEachOrdered(const Visitor& visit) const {
    Entries copy(data_.begin(), data_.end());
    sortByKey(copy);  // O(n log n)
    for (const auto& [id, data] : copy) visit(id, data);
}

std::size_t HashStorage::size() const { return data_.size(); }

void HashStorage::clear() {
    // Échange avec une table vide (même ressource) : libère aussi les buckets.
    std::pmr::unordered_map<int, SensorData> empty(data_.get_allocator());
    data_.swap(empty);
}

bool HashStorage::validate() const {
    for (const auto& [id, data] : data_) {
        if (id <= 0 || data.speed < 0 || data.flow < 0 || data.occupancy < 0) return false;
    }
    return true;
}

std::string HashStorage::name() const { return "hash"; }
