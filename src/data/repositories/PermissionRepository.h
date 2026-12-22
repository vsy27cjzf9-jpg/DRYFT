#ifndef DRYFT_PERMISSION_REPOSITORY_H
#define DRYFT_PERMISSION_REPOSITORY_H

#include "../ConnexionBD.h"
#include "../../business/services/ServiceAutorisation.h"

class PermissionRepository final
    : public IPermissionRepository {

private:

    ConnexionBD& bd;

public:

    explicit PermissionRepository(ConnexionBD& bd);

    bool possede(
        int roleId,
        const std::string& permission
    ) const override;
};

#endif