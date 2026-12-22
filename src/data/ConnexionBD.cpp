#include "ConnexionBD.h"

#include <stdexcept>
#include <limits>

ConnexionBD::ConnexionBD(
    const ParametresBD& p,
    const std::string& motDePasse
)
    : connexion(nullptr, PQfinish)
{
    const char* cles[] = {
        "host",
        "port",
        "dbname",
        "user",
        "password",
        "connect_timeout",
        "application_name",
        nullptr
    };

    const char* valeurs[] = {
        p.hote.c_str(),
        p.port.c_str(),
        p.base.c_str(),
        p.utilisateur.c_str(),
        motDePasse.c_str(),
        "5",
        "DRYFT",
        nullptr
    };

    connexion.reset(
        PQconnectdbParams(cles, valeurs, 0)
    );

    if (!estConnectee()) {

        throw std::runtime_error(
            connexion
                ? PQerrorMessage(connexion.get())
                : "Connexion impossible"
        );
    }

    if (PQsetClientEncoding(
        connexion.get(), "UTF8"
    ) != 0) {

        throw std::runtime_error(
            "Configuration UTF-8 impossible"
        );
    }
}


bool ConnexionBD::estConnectee() const {

    return connexion &&
        PQstatus(connexion.get()) == CONNECTION_OK;
}


ResultatSQL ConnexionBD::executer(
    const std::string& sql,
    const std::vector<
        std::optional<std::string>
    >& parametres
) const {

    if (!estConnectee()) {

        throw std::runtime_error(
            "Connexion indisponible"
        );
    }

    if (parametres.size() >
        static_cast<std::size_t>(
            std::numeric_limits<int>::max()
        )) {

        throw std::invalid_argument(
            "Trop de parametres SQL"
        );
    }

    std::vector<const char*> valeurs;

    valeurs.reserve(parametres.size());

    for (const auto& parametre : parametres) {

        if (parametre &&
            parametre->find('\0') != std::string::npos) {

            throw std::invalid_argument(
                "Parametre texte invalide"
            );
        }

        valeurs.push_back(
            parametre
                ? parametre->c_str()
                : nullptr
        );
    }

    ResultatSQL resultat(
        PQexecParams(
            connexion.get(),
            sql.c_str(),
            static_cast<int>(valeurs.size()),
            nullptr,
            valeurs.empty() ? nullptr : valeurs.data(),
            nullptr,
            nullptr,
            0
        ),
        PQclear
    );

    if (!resultat) {

        throw std::runtime_error(
            PQerrorMessage(connexion.get())
        );
    }

    ExecStatusType statut =
        PQresultStatus(resultat.get());

    if (statut != PGRES_TUPLES_OK &&
        statut != PGRES_COMMAND_OK) {

        throw std::runtime_error(
            PQresultErrorMessage(resultat.get())
        );
    }

    return resultat;
}