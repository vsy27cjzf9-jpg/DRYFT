#ifndef DRYFT_VEHICULE_REPOSITORY_H
#define DRYFT_VEHICULE_REPOSITORY_H

#include "../ConnexionBD.h"
#include "../../business/models/Vehicule.h"

#include <memory>
#include <vector>
#include <string>

class VehiculeRepository {

private:

    ConnexionBD& bd;
    std::string jeton;

    static std::unique_ptr<Vehicule> construire(
        PGresult* resultat,
        int ligne
    );

public:

    VehiculeRepository(
        ConnexionBD& bd,
        const std::string& jeton
    );

    std::vector<std::unique_ptr<Vehicule>>
        listerTous() const;

    std::vector<std::unique_ptr<Vehicule>>
        listerDisponibles() const;

    std::unique_ptr<Vehicule> trouverParId(
        std::int64_t id
    ) const;
};

#endif