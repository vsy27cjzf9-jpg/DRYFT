#ifndef DRYFT_CLIENT_REPOSITORY_H
#define DRYFT_CLIENT_REPOSITORY_H

#include "../ConnexionBD.h"
#include "../../business/models/Client.h"

#include <vector>
#include <optional>

class ClientRepository {

private:

    ConnexionBD& bd;

    static Client construire(
        PGresult* resultat,
        int ligne
    );

    std::int64_t enregistrer(
        const std::string& jeton,
        std::optional<std::int64_t> id,
        const Client& client
    ) const;

public:

    explicit ClientRepository(ConnexionBD& bd);

    std::vector<Client> listerTous(
        const std::string& jeton
    ) const;

    std::optional<Client> trouverParId(
        const std::string& jeton,
        std::int64_t id
    ) const;

    std::int64_t ajouter(
        const std::string& jeton,
        const Client& client
    ) const;

    void modifier(
        const std::string& jeton,
        const Client& client
    ) const;

    void desactiver(
        const std::string& jeton,
        std::int64_t id
    ) const;
};

#endif