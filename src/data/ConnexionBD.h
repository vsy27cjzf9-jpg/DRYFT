#ifndef DRYFT_CONNEXION_BD_H
#define DRYFT_CONNEXION_BD_H

#include <libpq-fe.h>

#include <memory>
#include <string>
#include <vector>
#include <optional>

struct ParametresBD {

    std::string hote = "localhost";
    std::string port = "5432";
    std::string base = "dryft_db";
    std::string utilisateur = "dryft_app";
};

using ResultatSQL =
    std::unique_ptr<PGresult, decltype(&PQclear)>;

class ConnexionBD {

private:

    std::unique_ptr<PGconn, decltype(&PQfinish)> connexion;

public:

    ConnexionBD(
        const ParametresBD& parametres,
        const std::string& motDePasse
    );

    ~ConnexionBD() = default;

    ConnexionBD(const ConnexionBD&) = delete;

    ConnexionBD& operator=(const ConnexionBD&) = delete;

    bool estConnectee() const;

    ResultatSQL executer(
        const std::string& sql,
        const std::vector<
            std::optional<std::string>
        >& parametres = {}
    ) const;
};

#endif