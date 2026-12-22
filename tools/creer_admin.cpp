#include <iostream>
#include <string>
#include <conio.h>

#include "../src/data/ConnexionBD.h"

std::string saisirMotDePasse(
    const std::string& message
) {
    std::cout << message;

    std::string motDePasse;
    int c;

    while ((c = _getch()) != '\r') {

        if (c == '\b') {

            if (!motDePasse.empty())
                motDePasse.pop_back();

        } else if (c == 0 || c == 224) {

            _getch();

        } else if (c >= 32) {

            motDePasse += static_cast<char>(c);
        }
    }

    std::cout << '\n';

    return motDePasse;
}

int main() {

    std::string nom;
    std::string prenom;
    std::string email;

    std::cout << "DRYFT - Creation administrateur\n";
    std::cout << "================================\n";

    std::cout << "Nom : ";
    std::getline(std::cin, nom);

    std::cout << "Prenom : ";
    std::getline(std::cin, prenom);

    std::cout << "Email : ";
    std::getline(std::cin, email);

    if (nom.empty() || prenom.empty() || email.empty()) {

        std::cerr << "Informations incompletes\n";

        return 1;
    }

    std::string motDePasse = saisirMotDePasse(
        "Mot de passe administrateur DRYFT : "
    );

    std::string confirmation = saisirMotDePasse(
        "Confirmer le mot de passe : "
    );

    if (motDePasse != confirmation) {

        std::cerr << "Les mots de passe sont differents\n";

        return 1;
    }

    std::string motDePasseBD = saisirMotDePasse(
        "Mot de passe PostgreSQL (postgres) : "
    );

    try {

        ParametresBD parametres;

        parametres.utilisateur = "postgres";

        ConnexionBD bd(parametres, motDePasseBD);

        auto resultat = bd.executer(
            "SELECT dryft.creer_utilisateur("
            "$1, $2, $3, $4, $5)",
            {
                nom,
                prenom,
                email,
                motDePasse,
                std::string("ADMIN")
            }
        );

        std::cout << "\nAdministrateur cree avec succes\n";

        std::cout << "ID : "
                  << PQgetvalue(resultat.get(), 0, 0)
                  << '\n';

        std::cout << "Email : " << email << '\n';

        std::cout << "Role : ADMIN\n";

    }
    catch (const std::exception&) {

        std::cerr
            << "Erreur lors de la creation du compte. "
            << "Verifiez les informations et le mot de passe PostgreSQL.\n";

        return 1;
    }

    return 0;
}