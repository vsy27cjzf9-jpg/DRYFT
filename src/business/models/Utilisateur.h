#ifndef DRYFT_UTILISATEUR_H
#define DRYFT_UTILISATEUR_H

#include <string>
#include <cstdint>

struct UtilisateurConnecte {

    std::int64_t id;

    std::string nom;
    std::string prenom;
    std::string email;

    int roleId;

    std::string roleCode;

    std::string jetonSession;
};

#endif