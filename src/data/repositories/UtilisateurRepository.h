#ifndef DRYFT_UTILISATEUR_REPOSITORY_H
#define DRYFT_UTILISATEUR_REPOSITORY_H

#include "../ConnexionBD.h"
#include "../../business/services/ServiceAuth.h"

class UtilisateurRepository final
    : public IAuthentificationRepository {

private:

    ConnexionBD& bd;

public:

    explicit UtilisateurRepository(ConnexionBD& bd);

    std::optional<UtilisateurConnecte> authentifier(
        const std::string& email,
        const std::string& motDePasse
    ) const override;

    void fermerSession(
        const std::string& jeton
    ) const override;
};

#endif