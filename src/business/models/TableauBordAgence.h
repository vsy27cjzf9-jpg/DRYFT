#ifndef DRYFT_TABLEAU_BORD_AGENCE_H
#define DRYFT_TABLEAU_BORD_AGENCE_H

#include <cstdint>

struct TableauBordAgence {

    int agenceId;

    std::int64_t totalVehicules;
    std::int64_t vehiculesDisponibles;

    std::int64_t reservationsConfirmees;
    std::int64_t locationsActives;

    std::int64_t montantFactureCentimes;
    std::int64_t montantEncaisseCentimes;
};

#endif