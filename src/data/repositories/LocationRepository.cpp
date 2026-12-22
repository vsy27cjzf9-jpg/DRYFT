#include "LocationRepository.h"

#include <stdexcept>

namespace
{
    std::optional<std::string> lireTexte(
        PGresult* res, int ligne, int colonne
    )
    {
        if (PQgetisnull(res, ligne, colonne))
        {
            return std::nullopt;
        }

        return std::string(
            PQgetvalue(res, ligne, colonne)
        );
    }

    std::optional<int> lireEntier(
        PGresult* res, int ligne, int colonne
    )
    {
        if (PQgetisnull(res, ligne, colonne))
        {
            return std::nullopt;
        }

        return std::stoi(
            PQgetvalue(res, ligne, colonne)
        );
    }
}

LocationRepository::LocationRepository(
    ConnexionBD& connexion
) : bd(connexion)
{
}

std::int64_t LocationRepository::preparer(
    const std::string& jeton,
    std::int64_t reservationId
) const
{
    auto resultat = bd.executer(
        "SELECT dryft.preparer_location("
        "$1::text, $2::bigint)",
        {
            jeton,
            std::to_string(reservationId)
        }
    );

    if (PQntuples(resultat.get()) != 1)
    {
        throw std::runtime_error(
            "Preparation du contrat impossible"
        );
    }

    return std::stoll(
        PQgetvalue(resultat.get(), 0, 0)
    );
}

void LocationRepository::demarrer(
    const std::string& jeton,
    std::int64_t locationId,
    int kilometrage,
    const std::string& carburant,
    const std::string& etat,
    const std::optional<std::string>& observations
) const
{
    bd.executer(
        "SELECT dryft.demarrer_location("
        "$1::text, $2::bigint, $3::integer, "
        "$4::numeric, $5::text, $6::text)",
        {
            jeton,
            std::to_string(locationId),
            std::to_string(kilometrage),
            carburant,
            etat,
            observations
        }
    );
}

void LocationRepository::cloturer(
    const std::string& jeton,
    std::int64_t locationId,
    int kilometrage,
    const std::string& carburant,
    const std::string& etat,
    const std::optional<std::string>& observations
) const
{
    bd.executer(
        "SELECT dryft.cloturer_location("
        "$1::text, $2::bigint, $3::integer, "
        "$4::numeric, $5::text, $6::text)",
        {
            jeton,
            std::to_string(locationId),
            std::to_string(kilometrage),
            carburant,
            etat,
            observations
        }
    );
}

std::vector<LocationPersistante>
LocationRepository::listerToutes(
    const std::string& jeton
) const
{
    auto resultat = bd.executer(
        "SELECT id, numero_contrat, reservation_id, "
        "vehicule_id, statut, date_depart, "
        "date_retour_reelle, km_depart, km_retour, "
        "tarif_journalier, forfait_km, "
        "prix_km_supplementaire, taux_remise, taux_taxe, "
        "carburant_depart, carburant_retour, "
        "etat_depart, etat_retour, "
        "observations_depart, observations_retour "
        "FROM dryft.lister_locations($1::text)",
        {jeton}
    );

    PGresult* res = resultat.get();

    std::vector<LocationPersistante> locations;

    for (int i = 0; i < PQntuples(res); ++i)
    {
        LocationPersistante l{};

        l.id = std::stoll(PQgetvalue(res, i, 0));
        l.numeroContrat = PQgetvalue(res, i, 1);

        l.reservationId =
            std::stoll(PQgetvalue(res, i, 2));

        l.vehiculeId =
            std::stoll(PQgetvalue(res, i, 3));

        l.statut = PQgetvalue(res, i, 4);

        l.dateDepart = lireTexte(res, i, 5);
        l.dateRetour = lireTexte(res, i, 6);

        l.kmDepart = lireEntier(res, i, 7);
        l.kmRetour = lireEntier(res, i, 8);

        l.tarif = {
            std::stoll(PQgetvalue(res, i, 9)),
            std::stoi(PQgetvalue(res, i, 10)),
            std::stoll(PQgetvalue(res, i, 11))
        };

        l.tauxRemise = PQgetvalue(res, i, 12);
        l.tauxTaxe = PQgetvalue(res, i, 13);

        l.carburantDepart = lireTexte(res, i, 14);
        l.carburantRetour = lireTexte(res, i, 15);

        l.etatDepart = lireTexte(res, i, 16);
        l.etatRetour = lireTexte(res, i, 17);

        l.observationsDepart = lireTexte(res, i, 18);
        l.observationsRetour = lireTexte(res, i, 19);

        locations.push_back(l);
    }

    return locations;
}