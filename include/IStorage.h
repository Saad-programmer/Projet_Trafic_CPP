#pragma once
#include <cstddef>
#include <functional>
#include <optional>
#include <string>

#include "SensorData.h"

// Contrat commun aux trois stratégies (pattern Strategy).
// Toutes les lectures renvoient des COPIES : l'appelant ne détient jamais
// de pointeur vers l'intérieur d'un conteneur.
class IStorage {
public:
    using Visitor = std::function<void(int, const SensorData&)>;

    IStorage() = default;
    // Copie et déplacement interdits : un moteur a un propriétaire unique.
    IStorage(const IStorage&) = delete;
    IStorage& operator=(const IStorage&) = delete;
    virtual ~IStorage() = default;

    // F01 : insère ou remplace. Renvoie true si la clé est nouvelle.
    virtual bool put(int id, const SensorData& data) = 0;
    // F02 : recherche exacte.
    virtual std::optional<SensorData> get(int id) const = 0;
    // F03 : renvoie false si la clé n'existe pas.
    virtual bool erase(int id) = 0;
    // F04 : clés de [low, high], triées.
    virtual Entries range(int low, int high) const = 0;
    // F05 : visite par clé croissante. Le visiteur ne doit pas modifier le moteur.
    virtual void forEachOrdered(const Visitor& visit) const = 0;
    // F06
    virtual std::size_t size() const = 0;
    virtual void clear() = 0;
    // F07 : vérifie la cohérence interne.
    virtual bool validate() const = 0;
    virtual std::string name() const = 0;
};
