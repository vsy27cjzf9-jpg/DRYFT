#include "ClientRepository.h"

#include <stdexcept>

static const std::string REQUETE_CLIENTS =

    "SELECT id, nom, prenom, cin, numero_permis, "
    "to_char(date_expiration_permis, 'YYYY-MM-DD'), "
    "telephone, email, adresse, actif, "
    "to_char(date_naissance, 'YYYY-MM-DD') "
    "FROM dryft.lister_clients($1, $2::bigint)";

ClientRepository::ClientRepository(
    ConnexionBD& bd
)
    : bd(bd)
{
}

Client ClientRepository::construire(
    PGresult* r,
    int ligne
) {
    Client client{};

    client.id = std::stoll(
        PQgetvalue(r, ligne, 0)
    );

    client.nom = PQgetvalue(r, ligne, 1);
    client.prenom = PQgetvalue(r, ligne, 2);
    client.cin = PQgetvalue(r, ligne, 3);

    client.numeroPermis =
        PQgetvalue(r, ligne, 4);

    client.dateExpirationPermis =
        PQgetvalue(r, ligne, 5);

    client.telephone =
        PQgetvalue(r, ligne, 6);

    if (!PQgetisnull(r, ligne, 7)) {

        client.email =
            PQgetvalue(r, ligne, 7);
    }

    if (!PQgetisnull(r, ligne, 8)) {

        client.adresse =
            PQgetvalue(r, ligne, 8);
    }

    client.actif = std::string(
        PQgetvalue(r, ligne, 9)
    ) == "t";

    if (!PQgetisnull(r, ligne, 10)) {

        client.dateNaissance =
            PQgetvalue(r, ligne, 10);
    }

    return client;
}


// READ : Tous les clients

std::vector<Client>
ClientRepository::listerTous(
    const std::string& jeton
) const {

    auto resultat = bd.executer(
        REQUETE_CLIENTS,
        {jeton, std::nullopt}
    );

    std::vector<Client> clients;

    for (int i = 0;
         i < PQntuples(resultat.get());
         i++) {

        clients.push_back(
            construire(resultat.get(), i)
        );
    }

    return clients;
}


// READ : Recherche par identifiant

std::optional<Client>
ClientRepository::trouverParId(
    const std::string& jeton,
    std::int64_t id
) const {

    if (id <= 0) {

        throw std::invalid_argument(
            "Identifiant invalide"
        );
    }

    auto resultat = bd.executer(
        REQUETE_CLIENTS,
        {jeton, std::to_string(id)}
    );

    if (PQntuples(resultat.get()) == 0) {
        return std::nullopt;
    }

    return construire(resultat.get(), 0);
}


// Methode commune CREATE / UPDATE

std::int64_t ClientRepository::enregistrer(
    const std::string& jeton,
    std::optional<std::int64_t> id,
    const Client& client
) const {

    std::optional<std::string> idSQL;

    if (id.has_value()) {
        idSQL = std::to_string(id.value());
    }

    auto resultat = bd.executer(

        "SELECT dryft.enregistrer_client("
        "$1, $2::bigint, $3, $4, $5, "
        "$6, $7::date, $8, $9, $10, $11::date)",

        {
            jeton,
            idSQL,
            client.nom,
            client.prenom,
            client.cin,
            client.numeroPermis,
            client.dateExpirationPermis,
            client.telephone,
            client.email,
            client.adresse,
            client.dateNaissance
        }
    );

    return std::stoll(
        PQgetvalue(resultat.get(), 0, 0)
    );
}


// CREATE : Ajouter un client

std::int64_t ClientRepository::ajouter(
    const std::string& jeton,
    const Client& client
) const {

    return enregistrer(
        jeton,
        std::nullopt,
        client
    );
}


// UPDATE : Modifier un client

void ClientRepository::modifier(
    const std::string& jeton,
    const Client& client
) const {

    if (client.id <= 0) {

        throw std::invalid_argument(
            "Identifiant client invalide"
        );
    }

    enregistrer(
        jeton,
        client.id,
        client
    );
}


// DELETE : Desactivation logique

void ClientRepository::desactiver(
    const std::string& jeton,
    std::int64_t id
) const {

    if (id <= 0) {

        throw std::invalid_argument(
            "Identifiant client invalide"
        );
    }

    bd.executer(
        "SELECT dryft.desactiver_client($1, $2)",
        {jeton, std::to_string(id)}
    );
}