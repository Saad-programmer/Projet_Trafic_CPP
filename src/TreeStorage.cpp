#include "TreeStorage.h"

TreeStorage::TreeStorage(std::pmr::memory_resource* resource) : data_(resource) {}

bool TreeStorage::put(int id, const SensorData& data) {
    checkKey(id);
    checkData(data);
    // insert_or_assign : insère, ou remplace si la clé existe.
    return data_.insert_or_assign(id, data).second;
}

std::optional<SensorData> TreeStorage::get(int id) const {
    const auto it = data_.find(id);
    if (it == data_.end()) return std::nullopt;
    return it->second;
}

bool TreeStorage::erase(int id) { return data_.erase(id) == 1; }

Entries TreeStorage::range(int low, int high) const {
    checkRange(low, high);
    Entries result;
    for (auto it = data_.lower_bound(low); it != data_.end() && it->first <= high; ++it) {
        result.emplace_back(it->first, it->second);
    }
    return result;
}

void TreeStorage::forEachOrdered(const Visitor& visit) const {
    for (const auto& [id, data] : data_) visit(id, data);
}

std::size_t TreeStorage::size() const { return data_.size(); }

void TreeStorage::clear() { data_.clear(); }

bool TreeStorage::validate() const {
    // Un seul index : on vérifie que le contenu respecte les règles.
    for (const auto& [id, data] : data_) {
        if (id <= 0 || data.speed < 0 || data.flow < 0 || data.occupancy < 0) return false;
    }
    return true;
}

std::string TreeStorage::name() const { return "tree"; }
