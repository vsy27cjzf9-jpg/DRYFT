#ifndef DRYFT_CLIENT_H
#define DRYFT_CLIENT_H

#include <cstdint>
#include <string>
#include <optional>

struct Client {

    std::int64_t id = 0;

    std::string nom;
    std::string prenom;
    std::string cin;
    std::string numeroPermis;
    std::string dateExpirationPermis;
    std::string telephone;

    std::optional<std::string> email;
    std::optional<std::string> adresse;

    bool actif = true;

    // Date de naissance au format YYYY-MM-DD
    std::optional<std::string> dateNaissance;
};

#endif