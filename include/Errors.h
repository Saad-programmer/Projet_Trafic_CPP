#pragma once
#include <stdexcept>
#include <string>

// Toutes les erreurs du moteur : un argument donné par l'appelant est incorrect.
// Une clé absente n'est PAS une erreur (get renvoie vide, erase renvoie false).
class StorageError : public std::invalid_argument {
public:
    explicit StorageError(const std::string& message) : std::invalid_argument(message) {}
};
