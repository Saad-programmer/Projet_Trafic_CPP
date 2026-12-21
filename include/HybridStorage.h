#pragma once
#include <map>
#include <memory_resource>
#include <unordered_map>

#include "IStorage.h"

// Deux index sur les MÊMES objets :
//   primary_ : unordered_map<int, SensorData>      -> PROPRIÉTAIRE des mesures
//   ordered_ : map<int, const SensorData*>         -> pointeurs NON propriétaires
//
// Pourquoi c'est sûr : dans un unordered_map, un rehash invalide les itérateurs
// mais PAS les pointeurs vers les éléments. L'adresse d'un SensorData reste donc
// stable jusqu'à son erase, clear ou la destruction du moteur.
//
// Invariant : mêmes clés dans les deux index, et ordered_[k] == &primary_[k].
class HybridStorage : public IStorage {
public:
    explicit HybridStorage(std::pmr::memory_resource* resource = std::pmr::get_default_resource());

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
    // L'ordre compte : ordered_ (observateur) est déclaré APRÈS primary_,
    // il est donc détruit AVANT les objets qu'il désigne.
    std::pmr::unordered_map<int, SensorData> primary_;
    std::pmr::map<int, const SensorData*> ordered_;
};
