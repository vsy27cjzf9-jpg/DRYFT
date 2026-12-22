#ifndef DRYFT_LOCATION_REPOSITORY_H
#define DRYFT_LOCATION_REPOSITORY_H

#include "../ConnexionBD.h"
#include "../../business/models/DossierLocation.h"

#include <vector>
#include <string>
#include <optional>

class LocationRepository
{
private:
    ConnexionBD& bd;

public:
    explicit LocationRepository(ConnexionBD& connexion);

    std::int64_t preparer(
        const std::string& jeton,
        std::int64_t reservationId
    ) const;

    void demarrer(
        const std::string& jeton,
        std::int64_t locationId,
        int kilometrage,
        const std::string& carburant,
        const std::string& etat,
        const std::optional<std::string>& observations =
            std::nullopt
    ) const;

    void cloturer(
        const std::string& jeton,
        std::int64_t locationId,
        int kilometrage,
        const std::string& carburant,
        const std::string& etat,
        const std::optional<std::string>& observations =
            std::nullopt
    ) const;

    std::vector<LocationPersistante> listerToutes(
        const std::string& jeton
    ) const;
};

#endif