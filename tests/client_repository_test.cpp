#include <iostream>
#include <string>
#include <conio.h>
#include <chrono>
#include <algorithm>
#include <stdexcept>

#include "../src/data/repositories/ClientRepository.h"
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

void verifier(
    const std::string& nom,
    bool condition
) {
    if (!condition) {

        throw std::runtime_error(
            "[FAIL] " + nom
        );
    }

    std::cout << "[PASS] " << nom << '\n';
}

int main() {

    auto motDePasseBD = saisirMotDePasse(
        "Mot de passe dryft_app : "
    );

    auto motDePasseAdmin = saisirMotDePasse(
        "Mot de passe administrateur DRYFT : "
    );

    try {

        ParametresBD parametres;

        ConnexionBD bd(
            parametres,
            motDePasseBD
        );

        UtilisateurRepository utilisateurs(bd);

        ServiceAuth auth(utilisateurs);

        auto admin = auth.connecter(
            "admin@dryft.local",
            motDePasseAdmin
        );

        if (!admin) {
            throw std::runtime_error(
                "Authentification impossible"
            );
        }

        ClientRepository repository(bd);

        const auto& jeton = admin->jetonSession;


        // Start temporary test transaction

        bd.executer("BEGIN");


        // Test 1: Create customer

        auto suffixe = std::to_string(
            std::chrono::system_clock::now()
                .time_since_epoch().count()
        );

        Client client;

        client.nom = "Test";
        client.prenom = "Client";
        client.cin = "TST-" + suffixe;

        client.numeroPermis =
            "PER-" + suffixe;

        client.dateExpirationPermis =
            "2035-12-31";
        client.dateNaissance = 
            "1990-01-01";

        client.telephone = "0600000000";

        client.id = repository.ajouter(
            jeton,
            client
        );

        verifier(
            "Creation client",
            client.id > 0
        );


        // Test 2: Find customer

        auto resultat = repository.trouverParId(
            jeton,
            client.id
        );

        verifier(
            "Recherche client",
            resultat.has_value() &&
            resultat->nom == "Test" &&
            resultat->actif
        );


        // Test 3: List customers

        auto clients = repository.listerTous(
            jeton
        );

        bool trouve = std::any_of(
            clients.begin(),
            clients.end(),
            [&](const Client& c) {
                return c.id == client.id;
            }
        );

        verifier(
            "Liste des clients",
            trouve
        );


        // Test 4: Update customer

        client.telephone = "0611111111";
        client.email = "test@example.com";

        repository.modifier(
            jeton,
            client
        );

        resultat = repository.trouverParId(
            jeton,
            client.id
        );

        verifier(
            "Modification client",
            resultat &&
            resultat->telephone == "0611111111" &&
            resultat->email == "test@example.com"
        );


        // Test 5: Deactivate customer

        repository.desactiver(
            jeton,
            client.id
        );

        resultat = repository.trouverParId(
            jeton,
            client.id
        );

        verifier(
            "Desactivation client",
            resultat && !resultat->actif
        );


        // Test 6: Rollback test data

        bd.executer("ROLLBACK");

        verifier(
            "Suppression des donnees de test",
            !repository.trouverParId(
                jeton, client.id
            )
        );


        // Test 7: Unauthorized access

        bool refuse = false;

        try {

            repository.listerTous(
                "jeton-invalide"
            );

        }
        catch (const std::runtime_error&) {
            refuse = true;
        }

        verifier(
            "Acces sans session refuse",
            refuse
        );

        auth.deconnecter(*admin);

        std::cout
            << "\nSUCCESS: 7/7 TESTS PASSED\n";

        return 0;
    }

    catch (const std::exception& e) {

        std::cerr << "Erreur : "
                  << e.what() << '\n';

        return 1;
    }
}