#include <iostream>
#include <string>
#include <memory>
#include <conio.h>

#include <libpq-fe.h>

std::string saisirMotDePasse() {

    std::string motDePasse;

    int caractere;

    while ((caractere = _getch()) != '\r') {

        if (caractere == '\b') {

            if (!motDePasse.empty()) {
                motDePasse.pop_back();
            }

        } else if (caractere == 0 || caractere == 224) {

            _getch();

        } else if (caractere >= 32) {

            motDePasse += static_cast<char>(caractere);
        }
    }

    std::cout << '\n';

    return motDePasse;
}

int main() {

    std::cout << "DRYFT - Connexion PostgreSQL\n";

    std::cout << "Mot de passe dryft_app : ";

    std::string motDePasse = saisirMotDePasse();

    const char* motsCles[] = {
        "host",
        "port",
        "dbname",
        "user",
        "password",
        "connect_timeout",
        nullptr
    };

    const char* valeurs[] = {
        "localhost",
        "5432",
        "dryft_db",
        "dryft_app",
        motDePasse.c_str(),
        "5",
        nullptr
    };

    std::unique_ptr<PGconn, decltype(&PQfinish)> connexion(
        PQconnectdbParams(motsCles, valeurs, 0),
        PQfinish
    );

    if (!connexion ||
        PQstatus(connexion.get()) != CONNECTION_OK) {

        std::cerr << "Erreur de connexion : ";

        if (connexion) {
            std::cerr << PQerrorMessage(connexion.get());
        }

        return 1;
    }

    std::cout << "[PASS] Connexion etablie\n";

    std::unique_ptr<PGresult, decltype(&PQclear)> resultat(
        PQexec(
            connexion.get(),
            "SELECT current_database(), "
            "current_user, current_schema(), "
            "(SELECT COUNT(*) FROM dryft.roles)"
        ),
        PQclear
    );

    if (!resultat ||
        PQresultStatus(resultat.get()) != PGRES_TUPLES_OK ||
        PQntuples(resultat.get()) != 1) {

        std::cerr << PQerrorMessage(connexion.get());

        return 1;
    }

    std::cout << "Database : "
              << PQgetvalue(resultat.get(), 0, 0) << '\n';

    std::cout << "Username : "
              << PQgetvalue(resultat.get(), 0, 1) << '\n';

    std::cout << "Schema : "
              << PQgetvalue(resultat.get(), 0, 2) << '\n';

    std::cout << "Roles : "
              << PQgetvalue(resultat.get(), 0, 3) << '\n';

    std::cout << "\n[PASS] Requete executee\n";

    return 0;
}