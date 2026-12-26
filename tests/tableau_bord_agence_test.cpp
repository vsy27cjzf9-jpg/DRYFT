#include <iostream>
#include <iomanip>
#include <string>
#include <stdexcept>
#include <optional>
#include <conio.h>

#include "../src/data/ConnexionBD.h"
#include "../src/data/repositories/UtilisateurRepository.h"
#include "../src/data/repositories/TableauBordAgenceRepository.h"
#include "../src/business/services/ServiceAuth.h"

std::string lireMotDePasse(const std::string& message)
{
    std::cout << message << std::flush;

    std::string motDePasse;

    int c;

    while ((c = _getch()) != '\r') {

        if (c == '\b') {
            if (!motDePasse.empty())
                motDePasse.pop_back();
        }
        else if (c == 0 || c == 224) {
            _getch();
        }
        else if (c >= 32) {
            motDePasse += static_cast<char>(c);
        }
    }

    std::cout << '\n';

    return motDePasse;
}

void afficher(const TableauBordAgence& t)
{
    std::cout << "\nAGENCE " << t.agenceId << '\n';
    std::cout << "----------------------------\n";

    std::cout << "Vehicules : "
              << t.totalVehicules << '\n';

    std::cout << "Disponibles : "
              << t.vehiculesDisponibles << '\n';

    std::cout << "Reservations confirmees : "
              << t.reservationsConfirmees << '\n';

    std::cout << "Locations actives : "
              << t.locationsActives << '\n';

    std::cout << std::fixed << std::setprecision(2);

    std::cout << "Montant facture : "
              << t.montantFactureCentimes / 100.0
              << " DH\n";

    std::cout << "Montant encaisse : "
              << t.montantEncaisseCentimes / 100.0
              << " DH\n";
}

int main()
{
    int total = 0;
    int reussis = 0;

    auto verifier = [&](const std::string& nom, bool condition)
    {
        ++total;

        if (condition) {
            ++reussis;
            std::cout << "[PASS] " << nom << '\n';
        }
        else {
            std::cout << "[FAIL] " << nom << '\n';
        }
    };

    try {

        ParametresBD parametres;
        parametres.utilisateur = "postgres";

        ConnexionBD bd(
            parametres,
            lireMotDePasse("Mot de passe postgres : ")
        );

        bd.executer("BEGIN");

        try {

            // Identifiants temporaires

            auto identifiants = bd.executer(
                "SELECT txid_current()::text, "
                "encode(dryft_crypto.gen_random_bytes(20), 'hex')"
            );

            std::string suffixe =
                PQgetvalue(identifiants.get(), 0, 0);

            std::string password =
                PQgetvalue(identifiants.get(), 0, 1);

            // Creation des comptes de test

            auto creerCompte = [&](
                const std::string& nom,
                const std::string& role,
                std::optional<std::string> agence
            ) {

                std::string email =
                    nom + "." + suffixe + "@dryft.local";

                auto resultat = bd.executer(
                    "INSERT INTO dryft.utilisateurs "
                    "(nom, prenom, email, mot_de_passe_hash, "
                    "role_id, agence_id) "
                    "SELECT 'Test', 'DRYFT', $1, "
                    "dryft_crypto.crypt("
                    "$2, dryft_crypto.gen_salt('bf', 10)), "
                    "r.id, $4::integer "
                    "FROM dryft.roles r "
                    "WHERE r.code = $3 "
                    "RETURNING id",
                    {email, password, role, agence}
                );

                if (PQntuples(resultat.get()) != 1) {
                    throw std::runtime_error(
                        "Creation compte temporaire impossible"
                    );
                }

                return email;
            };

            auto emailA = creerCompte(
                "agence.a",
                "RESPONSABLE_AGENCE",
                std::string("2")
            );

            auto emailB = creerCompte(
                "agence.b",
                "RESPONSABLE_AGENCE",
                std::string("3")
            );

            auto emailTech = creerCompte(
                "technicien",
                "TECHNICIEN",
                std::nullopt
            );

            // Valeurs attendues avant restriction des droits

            auto compterVehicules = [&](int agence)
            {
                auto resultat = bd.executer(
                    "SELECT COUNT(*) FROM dryft.vehicules "
                    "WHERE agence_id = $1::integer",
                    {std::to_string(agence)}
                );

                return std::stoll(
                    PQgetvalue(resultat.get(), 0, 0)
                );
            };

            auto totalA = compterVehicules(2);
            auto totalB = compterVehicules(3);

            // Simulation de l'utilisateur applicatif

            bd.executer("SET LOCAL ROLE dryft_app");

            UtilisateurRepository utilisateurs(bd);
            ServiceAuth auth(utilisateurs);

            TableauBordAgenceRepository repository(bd);

            auto sessionA = auth.connecter(emailA, password);
            auto sessionB = auth.connecter(emailB, password);
            auto sessionTech = auth.connecter(emailTech, password);

            if (!sessionA || !sessionB || !sessionTech) {

                throw std::runtime_error(
                    "Authentification des comptes de test impossible"
                );
            }

            verifier(
                "Authentification des responsables",
                true
            );

            // Tableau de bord agence A

            auto tableauA = repository.consulter(
                sessionA->jetonSession
            );

            afficher(tableauA);

            verifier(
                "Tableau de bord agence A",
                tableauA.agenceId == 2 &&
                tableauA.totalVehicules == totalA
            );

            // Tableau de bord agence B

            auto tableauB = repository.consulter(
                sessionB->jetonSession
            );

            afficher(tableauB);

            verifier(
                "Tableau de bord agence B",
                tableauB.agenceId == 3 &&
                tableauB.totalVehicules == totalB
            );

            // Isolation des operations refusees

            auto accesRefuse = [&](const std::string& jeton)
            {
                bd.executer("SAVEPOINT test_refus");

                bool refuse = false;

                try {
                    repository.consulter(jeton);
                }
                catch (const std::exception& e) {

                    refuse =
                        std::string(e.what()).find(
                            "Acces refuse"
                        ) != std::string::npos;
                }

                bd.executer(
                    "ROLLBACK TO SAVEPOINT test_refus"
                );

                bd.executer(
                    "RELEASE SAVEPOINT test_refus"
                );

                return refuse;
            };

            verifier(
                "Technicien non autorise",
                accesRefuse(sessionTech->jetonSession)
            );

            verifier(
                "Session invalide refusee",
                accesRefuse("jeton-invalide")
            );

            const std::string ancienJeton =
                sessionA->jetonSession;

            auth.deconnecter(*sessionA);

            verifier(
                "Session revoquee refusee",
                accesRefuse(ancienJeton)
            );

            auth.deconnecter(*sessionB);
            auth.deconnecter(*sessionTech);

            // Suppression des comptes et sessions temporaires

            bd.executer("ROLLBACK");
        }

        catch (...) {
            bd.executer("ROLLBACK");
            throw;
        }

        std::cout << "\n============================\n";

        std::cout << "RESULTAT : "
                  << reussis << "/" << total
                  << " TESTS PASSED\n";

        return reussis == total ? 0 : 1;
    }

    catch (const std::exception& e) {

        std::cerr << "[ERREUR] "
                  << e.what() << '\n';

        return 1;
    }
}