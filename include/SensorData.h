#pragma once
#include <utility>
#include <vector>

// Mesures de trafic d'un capteur (section 3 du cahier des charges).
struct SensorData {
    double speed = 0.0;      // vitesse moyenne en km/h
    double flow = 0.0;       // débit en véhicules/heure
    double occupancy = 0.0;  // taux d'occupation en %

    bool operator==(const SensorData&) const = default;  // C++20
};

// Une entrée du moteur : (identifiant, mesures).
using Entry = std::pair<int, SensorData>;
using Entries = std::vector<Entry>;

// Plages de validité choisies.
constexpr double kMaxSpeed = 300.0;
constexpr double kMaxFlow = 20000.0;
constexpr double kMaxOccupancy = 100.0;

// Lèvent une exception si la clé ou une mesure est incorrecte.
void checkKey(int id);
void checkData(const SensorData& data);
void checkRange(int low, int high);
