#include "HybridStorage.h"

HybridStorage::HybridStorage(std::pmr::memory_resource* resource)
    : primary_(resource), ordered_(resource) {}

bool HybridStorage::put(int id, const SensorData& data) {
    checkKey(id);
    checkData(data);

    const auto existing = primary_.find(id);
    if (existing != primary_.end()) {
        // Remplacement en place : copier trois double ne peut pas échouer,
        // et l'index ordonné voit la nouvelle valeur (même objet).
        existing->second = data;
        return false;
    }

    // Étape 1 : insertion dans l'index propriétaire. Si elle lève une
    // exception, rien n'a changé.
    const auto inserted = primary_.emplace(id, data).first;
    try {
        // Étape 2 : insertion dans l'index ordonné.
        ordered_.emplace(id, &inserted->second);
    } catch (...) {
        primary_.erase(inserted);  // ROLLBACK de l'étape 1
        throw;                     // l'appelant est informé de l'échec
    }
    return true;
}

std::optional<SensorData> HybridStorage::get(int id) const {
    const auto it = primary_.find(id);  // O(1) en moyenne
    if (it == primary_.end()) return std::nullopt;
    return it->second;
}

bool HybridStorage::erase(int id) {
    const auto it = primary_.find(id);
    if (it == primary_.end()) return false;
    ordered_.erase(id);  // d'abord l'observateur...
    primary_.erase(it);  // ...puis l'objet observé
    return true;
}

Entries HybridStorage::range(int low, int high) const {
    checkRange(low, high);
    Entries result;
    for (auto it = ordered_.lower_bound(low); it != ordered_.end() && it->first <= high; ++it) {
        result.emplace_back(it->first, *it->second);
    }
    return result;
}

void HybridStorage::forEachOrdered(const Visitor& visit) const {
    for (const auto& [id, pointer] : ordered_) visit(id, *pointer);
}

std::size_t HybridStorage::size() const { return primary_.size(); }

void HybridStorage::clear() {
    // La table vide est créée en premier : si cela échouait, rien ne changerait.
    std::pmr::unordered_map<int, SensorData> empty(primary_.get_allocator());
    ordered_.clear();
    primary_.swap(empty);
}

bool HybridStorage::validate() const {
    if (primary_.size() != ordered_.size()) return false;
    for (const auto& [id, pointer] : ordered_) {
        const auto it = primary_.find(id);
        if (it == primary_.end() || &it->second != pointer) return false;
    }
    return true;
}

std::string HybridStorage::name() const { return "hybrid"; }
