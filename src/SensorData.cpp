#include "SensorData.h"

#include <cmath>
#include <string>

#include "Errors.h"

namespace {
void checkValue(double value, double max, const std::string& name) {
    // isfinite refuse NaN et l'infini.
    if (!std::isfinite(value) || value < 0.0 || value > max) {
        throw StorageError(name + " hors de la plage [0, " + std::to_string(static_cast<int>(max)) + "]");
    }
}
}  // namespace

void checkKey(int id) {
    if (id <= 0) throw StorageError("l'identifiant doit etre > 0");
}

void checkData(const SensorData& data) {
    checkValue(data.speed, kMaxSpeed, "vitesse");
    checkValue(data.flow, kMaxFlow, "debit");
    checkValue(data.occupancy, kMaxOccupancy, "occupation");
}

void checkRange(int low, int high) {
    if (low > high) throw StorageError("intervalle inverse");
}
