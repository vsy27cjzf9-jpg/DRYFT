#include <iostream>
#include <iomanip>
#include <string>
#include <stdexcept>
#include <conio.h>

#include "../src/data/ConnexionBD.h"
#include "../src/data/repositories/VehiculeRepository.h"
#include "../src/data/repositories/UtilisateurRepository.h"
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

        ConnexionBD bd(
            parametres,
            lireMotDePasse("Mot de passe dryft_app : ")
        );

        UtilisateurRepository utilisateurs(bd);
        ServiceAuth auth(utilisateurs);

        auto session = auth.connecter(
            "admin@dryft.local",
            lireMotDePasse(
                "Mot de passe administrateur DRYFT : "
            )
        );

        if (!session) {
            throw std::runtime_error(
                "Authentification refusee"
            );
        }

        const std::string jeton = session->jetonSession;

        VehiculeRepository repository(bd, jeton);

        try {

            auto flotte = repository.listerTous();

            std::cout << "\nDRYFT - FLOTTE AUTOMOBILE\n";
            std::cout << "============================\n";

            for (const auto& v : flotte) {

                std::cout << v->getId() << " | "
                          << v->getMarque() << " "
                          << v->getModele() << " | "
                          << v->getCategorie() << " | "
                          << std::fixed
                          << std::setprecision(2)
                          << v->getTarif().tarifJournalier / 100.0
                          << " DH/jour\n";
            }

            std::cout << "\nNombre de vehicules : "
                      << flotte.size() << '\n';

            verifier(
                "Liste des vehicules",
                !flotte.empty()
            );

            auto disponibles =
                repository.listerDisponibles();

            bool filtreValide = true;

            for (const auto& v : disponibles) {

                if (v->getStatut() !=
                    StatutVehicule::DISPONIBLE) {

                    filtreValide = false;
                }
            }

            verifier(
                "Filtrage des vehicules",
                filtreValide
            );

            if (!flotte.empty()) {

                auto vehicule = repository.trouverParId(
                    flotte.front()->getId()
                );

                verifier(
                    "Recherche par ID",
                    vehicule &&
                    vehicule->getId() ==
                        flotte.front()->getId()
                );
            }
            else {
                verifier("Recherche par ID", false);
            }

            bool sessionInvalideRefusee = false;

            try {

                VehiculeRepository repositoryInvalide(
                    bd,
                    "jeton-invalide"
                );

                repositoryInvalide.listerTous();
            }

            catch (const std::exception& e) {

                sessionInvalideRefusee =
                    std::string(e.what()).find(
                        "Acces refuse"
                    ) != std::string::npos;
            }

            verifier(
                "Session invalide refusee",
                sessionInvalideRefusee
            );
        }

        catch (...) {
            auth.deconnecter(*session);
            throw;
        }

        auth.deconnecter(*session);

        bool sessionRevoqueeRefusee = false;

        try {
            repository.listerTous();
        }

        catch (const std::exception& e) {

            sessionRevoqueeRefusee =
                std::string(e.what()).find(
                    "Acces refuse"
                ) != std::string::npos;
        }

        verifier(
            "Session revoquee refusee",
            sessionRevoqueeRefusee
        );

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