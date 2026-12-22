#include <iostream>
#include <string>
#include <conio.h>
#include <stdexcept>

#include "../src/data/ConnexionBD.h"

int main() {

    std::cout << "Mot de passe dryft_app : ";

    std::string motDePasse;

    int c;

    while ((c = _getch()) != '\r') {

        if (c == '\b') {

            if (!motDePasse.empty()) {
                motDePasse.pop_back();
            }

        } else if (c == 0 || c == 224) {
            _getch();

        } else if (c >= 32) {
            motDePasse += static_cast<char>(c);
        }
    }

    std::cout << '\n';

    try {

        ParametresBD parametres;

        ConnexionBD bd(parametres, motDePasse);

        if (!bd.estConnectee()) {
            return 1;
        }

        std::cout << "[PASS] Connexion RAII\n";


        auto roles = bd.executer(
            "SELECT code FROM dryft.roles WHERE code = $1",
            {std::string("ADMIN")}
        );

        if (PQntuples(roles.get()) != 1 ||
            std::string(PQgetvalue(roles.get(), 0, 0))
                != "ADMIN") {

            return 1;
        }

        std::cout << "[PASS] Requete parametree\n";


        auto texte = bd.executer(
            "SELECT $1::text",
            {std::string("O'Reilly")}
        );

        if (std::string(PQgetvalue(texte.get(), 0, 0))
            != "O'Reilly") {

            return 1;
        }

        std::cout << "[PASS] Protection des valeurs SQL\n";


        auto valeurNulle = bd.executer(
            "SELECT $1::text IS NULL",
            {std::nullopt}
        );

        if (std::string(
            PQgetvalue(valeurNulle.get(), 0, 0)
        ) != "t") {

            return 1;
        }

        std::cout << "[PASS] Gestion des valeurs NULL\n";

        std::cout << "\nSUCCESS: 4/4 TESTS PASSED\n";

    }
    catch (const std::exception& e) {

        std::cerr << "Erreur : " << e.what() << '\n';

        return 1;
    }

    return 0;
}