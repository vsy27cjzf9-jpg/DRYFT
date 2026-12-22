#ifndef DRYFT_SERVICE_AUTH_H
#define DRYFT_SERVICE_AUTH_H

#include "../models/Utilisateur.h"

#include <optional>
#include <string>

class IAuthentificationRepository {

public:

    virtual ~IAuthentificationRepository() = default;

    virtual std::optional<UtilisateurConnecte> authentifier(
        const std::string& email,
        const std::string& motDePasse
    ) const = 0;

    virtual void fermerSession(
        const std::string& jeton
    ) const = 0;
};

class ServiceAuth {

private:

    IAuthentificationRepository& repository;

public:

    explicit ServiceAuth(
        IAuthentificationRepository& repository
    )
        : repository(repository)
    {
    }

    std::optional<UtilisateurConnecte> connecter(
        const std::string& email,
        const std::string& motDePasse
    ) const {

        if (email.empty() ||
            email.size() > 254 ||
            motDePasse.empty() ||
            motDePasse.size() > 72) {

            return std::nullopt;
        }

        return repository.authentifier(
            email,
            motDePasse
        );
    }

    void deconnecter(
        UtilisateurConnecte& utilisateur
    ) const {

        if (!utilisateur.jetonSession.empty()) {

            repository.fermerSession(
                utilisateur.jetonSession
            );

            utilisateur.jetonSession.clear();
        }
    }
};

#endif