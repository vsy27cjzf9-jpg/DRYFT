#include "TableauBordAgenceRepository.h"

#include <stdexcept>
#include <string>

TableauBordAgenceRepository::TableauBordAgenceRepository(
    ConnexionBD& bd
)
    : bd(bd)
{
}

static std::int64_t lireEntier(
    PGresult* resultat,
    int colonne
)
{
    if (PQgetisnull(resultat, 0, colonne)) {

        throw std::runtime_error(
            "Indicateur manquant"
        );
    }

    std::string valeur =
        PQgetvalue(resultat, 0, colonne);

    std::size_t position = 0;

    auto nombre = std::stoll(valeur, &position);

    if (position != valeur.size()) {

        throw std::runtime_error(
            "Indicateur numerique invalide"
        );
    }

    return nombre;
}

TableauBordAgence
TableauBordAgenceRepository::consulter(
    const std::string& jeton
) const
{
    auto resultat = bd.executer(
        "SELECT * "
        "FROM dryft.tableau_bord_agence($1::text)",
        {jeton}
    );

    if (PQntuples(resultat.get()) != 1 ||
        PQnfields(resultat.get()) != 7) {

        throw std::runtime_error(
            "Tableau de bord indisponible"
        );
    }

    return TableauBordAgence{
        static_cast<int>(
            lireEntier(resultat.get(), 0)
        ),
        lireEntier(resultat.get(), 1),
        lireEntier(resultat.get(), 2),
        lireEntier(resultat.get(), 3),
        lireEntier(resultat.get(), 4),
        lireEntier(resultat.get(), 5),
        lireEntier(resultat.get(), 6)
    };
}