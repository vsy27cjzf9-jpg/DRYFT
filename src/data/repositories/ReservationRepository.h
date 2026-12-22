#ifndef DRYFT_RESERVATION_REPOSITORY_H
#define DRYFT_RESERVATION_REPOSITORY_H

#include "../ConnexionBD.h"
#include "../../business/models/DossierLocation.h"

#include <vector>
#include <string>

class ReservationRepository
{
private:
    ConnexionBD& bd;

public:
    explicit ReservationRepository(ConnexionBD& connexion);

    std::int64_t creer(
        const std::string& jeton,
        std::int64_t clientId,
        std::int64_t vehiculeId,
        const std::string& dateDebut,
        const std::string& dateFin,
        int agenceDepartId,
        int agenceRetourId
    ) const;

    std::vector<ReservationPersistante> listerTous(
        const std::string& jeton
    ) const;

    void annuler(
        const std::string& jeton,
        std::int64_t reservationId
    ) const;
};

#endif