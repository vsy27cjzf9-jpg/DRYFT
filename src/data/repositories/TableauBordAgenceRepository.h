#ifndef DRYFT_TABLEAU_BORD_AGENCE_REPOSITORY_H
#define DRYFT_TABLEAU_BORD_AGENCE_REPOSITORY_H

#include "../ConnexionBD.h"
#include "../../business/models/TableauBordAgence.h"

#include <string>

class TableauBordAgenceRepository {

private:

    ConnexionBD& bd;

public:

    explicit TableauBordAgenceRepository(
        ConnexionBD& bd
    );

    TableauBordAgence consulter(
        const std::string& jeton
    ) const;
};

#endif