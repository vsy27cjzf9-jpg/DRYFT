#include "PermissionRepository.h"

PermissionRepository::PermissionRepository(
    ConnexionBD& bd
)
    : bd(bd)
{
}

bool PermissionRepository::possede(
    int roleId,
    const std::string& permission
) const {

    auto resultat = bd.executer(

        "SELECT EXISTS ("
        "SELECT 1 "
        "FROM dryft.role_permissions rp "
        "JOIN dryft.permissions p "
        "ON p.id = rp.permission_id "
        "WHERE rp.role_id = $1 "
        "AND p.code = $2"
        ")",

        {
            std::to_string(roleId),
            permission
        }
    );

    return std::string(
        PQgetvalue(resultat.get(), 0, 0)
    ) == "t";
}