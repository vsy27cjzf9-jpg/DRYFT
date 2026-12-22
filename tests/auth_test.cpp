#include <iostream>
#include <string>
#include <conio.h>

#include "../src/data/repositories/UtilisateurRepository.h"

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

    std::string motDePasseBD = saisirMotDePasse(
        "Mot de passe dryft_app : "
    );

    std::string motDePasseAdmin = saisirMotDePasse(
        "Mot de passe administrateur DRYFT : "
    );

    try {

        ParametresBD parametres;

        ConnexionBD bd(parametres, motDePasseBD);

        UtilisateurRepository repository(bd);

        ServiceAuth auth(repository);


        // Test 1: Valid login

        auto utilisateur = auth.connecter(
            "admin@dryft.local",
            motDePasseAdmin
        );

        if (!utilisateur ||
            utilisateur->roleCode != "ADMIN") {

            std::cerr << "[FAIL] Connexion administrateur\n";

            return 1;
        }

        std::cout << "[PASS] Connexion administrateur\n";

        std::cout << "Bienvenue "
                  << utilisateur->prenom << " "
                  << utilisateur->nom << '\n';

        std::cout << "Role : "
                  << utilisateur->roleCode << '\n';


        // Test 2: Incorrect password

        if (auth.connecter("admin@dryft.local", "x")) {
            return 1;
        }

        std::cout << "[PASS] Mot de passe incorrect refuse\n";


        // Test 3: Unknown email

        if (auth.connecter(
            "inconnu-test@dryft.local",
            motDePasseAdmin
        )) {
            return 1;
        }

        std::cout << "[PASS] Utilisateur inconnu refuse\n";


        // Test 4: Empty input

        if (auth.connecter("", "")) {
            return 1;
        }

        std::cout << "[PASS] Champs vides refuses\n";


        // Test 5: Hash access protection

        auto protection = bd.executer(
            "SELECT has_column_privilege("
            "current_user, "
            "'dryft.utilisateurs', "
            "'mot_de_passe_hash', "
            "'SELECT')"
        );

        if (std::string(
            PQgetvalue(protection.get(), 0, 0)
        ) != "f") {
            return 1;
        }

        std::cout << "[PASS] Hash inaccessible\n";

        // Test 6: Session token generated

if (utilisateur->jetonSession.size() != 64) {
    return 1;
}

std::cout << "[PASS] Session generee\n";


// Test 7: Verify permission on the database

auto permission = bd.executer(
    "SELECT dryft.exiger_permission($1, $2)",
    {
        utilisateur->jetonSession,
        std::string("CLIENTS_LECTURE")
    }
);

if (std::stoll(
    PQgetvalue(permission.get(), 0, 0)
) != utilisateur->id) {
    return 1;
}

std::cout << "[PASS] Autorisation serveur validee\n";


// Test 8: Invalid session rejected

std::string jetonInvalide =
    utilisateur->jetonSession;

jetonInvalide[0] =
    jetonInvalide[0] == '0' ? '1' : '0';

bool refuse = false;

try {

    bd.executer(
        "SELECT dryft.exiger_permission($1, $2)",
        {
            jetonInvalide,
            std::string("CLIENTS_LECTURE")
        }
    );

}
catch (const std::runtime_error&) {
    refuse = true;
}

if (!refuse) {
    return 1;
}

std::cout << "[PASS] Session invalide refusee\n";


// Test 9: Logout and token revocation

std::string ancienJeton =
    utilisateur->jetonSession;

auth.deconnecter(*utilisateur);

refuse = false;

try {

    bd.executer(
        "SELECT dryft.exiger_permission($1, $2)",
        {
            ancienJeton,
            std::string("CLIENTS_LECTURE")
        }
    );

}
catch (const std::runtime_error&) {
    refuse = true;
}

if (!refuse ||
    !utilisateur->jetonSession.empty()) {

    return 1;
}

std::cout << "[PASS] Deconnexion et revocation\n";

std::cout << "\nSUCCESS: 9/9 TESTS PASSED\n";

    }
    catch (const std::exception&) {

        std::cerr << "Erreur authentification ou connexion\n";

        return 1;
    }

    return 0;
}