#include "ReservationRepository.h"

#include <stdexcept>

ReservationRepository::ReservationRepository(
    ConnexionBD& connexion
) : bd(connexion)
{
}

std::int64_t ReservationRepository::creer(
    const std::string& jeton,
    std::int64_t clientId,
    std::int64_t vehiculeId,
    const std::string& dateDebut,
    const std::string& dateFin,
    int agenceDepartId,
    int agenceRetourId
) const
{
    auto resultat = bd.executer(
        "SELECT dryft.creer_reservation("
        "$1::text, $2::bigint, $3::bigint, "
        "$4::timestamptz, $5::timestamptz, "
        "$6::integer, $7::integer)",
        {
            jeton,
            std::to_string(clientId),
            std::to_string(vehiculeId),
            dateDebut,
            dateFin,
            std::to_string(agenceDepartId),
            std::to_string(agenceRetourId)
        }
    );

    if (PQntuples(resultat.get()) != 1)
    {
        throw std::runtime_error(
            "Creation de reservation impossible"
        );
    }

    return std::stoll(
        PQgetvalue(resultat.get(), 0, 0)
    );
}

std::vector<ReservationPersistante>
ReservationRepository::listerTous(
    const std::string& jeton
) const
{
    auto resultat = bd.executer(
        "SELECT id, client_id, vehicule_id, "
        "date_debut, date_fin, statut, "
        "agence_depart_id, agence_retour_id, "
        "tarif_journalier, forfait_km, "
        "prix_km_supplementaire "
        "FROM dryft.lister_reservations($1::text)",
        {jeton}
    );

    std::vector<ReservationPersistante> reservations;

    PGresult* res = resultat.get();

    for (int i = 0; i < PQntuples(res); ++i)
    {
        ReservationPersistante r{};

        r.id = std::stoll(PQgetvalue(res, i, 0));
        r.clientId = std::stoll(PQgetvalue(res, i, 1));
        r.vehiculeId = std::stoll(PQgetvalue(res, i, 2));

        r.dateDebut = PQgetvalue(res, i, 3);
        r.dateFin = PQgetvalue(res, i, 4);
        r.statut = PQgetvalue(res, i, 5);

        r.agenceDepartId =
            std::stoi(PQgetvalue(res, i, 6));

        r.agenceRetourId =
            std::stoi(PQgetvalue(res, i, 7));

        r.tarif = {
            std::stoll(PQgetvalue(res, i, 8)),
            std::stoi(PQgetvalue(res, i, 9)),
            std::stoll(PQgetvalue(res, i, 10))
        };

        reservations.push_back(r);
    }

    return reservations;
}

void ReservationRepository::annuler(
    const std::string& jeton,
    std::int64_t reservationId
) const
{
    bd.executer(
        "SELECT dryft.annuler_reservation("
        "$1::text, $2::bigint)",
        {
            jeton,
            std::to_string(reservationId)
        }
    );
}