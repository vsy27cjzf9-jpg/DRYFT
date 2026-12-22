#include "UtilisateurRepository.h"

#include <stdexcept>

UtilisateurRepository::UtilisateurRepository(
    ConnexionBD& bd
)
    : bd(bd)
{
}

std::optional<UtilisateurConnecte>
UtilisateurRepository::authentifier(
    const std::string& email,
    const std::string& motDePasse
) const {

    auto resultat = bd.executer(

        "SELECT utilisateur_id, nom, prenom, "
        "email, role_id, role_code, jeton "
        "FROM dryft.ouvrir_session($1, $2)",

        {email, motDePasse}
    );

    if (PQntuples(resultat.get()) == 0) {
        return std::nullopt;
    }

    if (PQntuples(resultat.get()) != 1) {

        throw std::runtime_error(
            "Resultat authentification invalide"
        );
    }

    UtilisateurConnecte utilisateur{};

    utilisateur.id = std::stoll(
        PQgetvalue(resultat.get(), 0, 0)
    );

    utilisateur.nom =
        PQgetvalue(resultat.get(), 0, 1);

    utilisateur.prenom =
        PQgetvalue(resultat.get(), 0, 2);

    utilisateur.email =
        PQgetvalue(resultat.get(), 0, 3);

    utilisateur.roleId = std::stoi(
        PQgetvalue(resultat.get(), 0, 4)
    );

    utilisateur.roleCode =
        PQgetvalue(resultat.get(), 0, 5);

    utilisateur.jetonSession =
        PQgetvalue(resultat.get(), 0, 6);

    return utilisateur;
}

void UtilisateurRepository::fermerSession(
    const std::string& jeton
) const {

    bd.executer(
        "SELECT dryft.fermer_session($1)",
        {jeton}
    );
}