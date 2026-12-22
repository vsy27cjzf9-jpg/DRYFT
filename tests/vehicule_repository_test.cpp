#include <iostream>
#include <iomanip>
#include <string>
#include <conio.h>

#include "../src/data/repositories/VehiculeRepository.h"

int main() {

    std::cout << "Mot de passe dryft_app : ";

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

    try {

        ParametresBD parametres;

        ConnexionBD bd(parametres, motDePasse);

        VehiculeRepository repository(bd);

        auto flotte = repository.listerTous();

        std::cout << "DRYFT - FLOTTE AUTOMOBILE\n";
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

        if (flotte.empty()) {
            return 1;
        }

        std::cout << "[PASS] Liste des vehicules\n";

        auto disponibles =
            repository.listerDisponibles();

        std::cout << "Disponibles : "
                  << disponibles.size() << '\n';

        for (const auto& v : disponibles) {

            if (v->getStatut() !=
                StatutVehicule::DISPONIBLE) {
                return 1;
            }
        }

        std::cout << "[PASS] Filtrage des vehicules\n";

        auto vehicule = repository.trouverParId(
            flotte[0]->getId()
        );

        if (!vehicule ||
            vehicule->getId() != flotte[0]->getId()) {
            return 1;
        }

        std::cout << "[PASS] Recherche par ID\n";

        std::cout << "\nSUCCESS: 3/3 TESTS PASSED\n";
    }

    catch (const std::exception& e) {

        std::cerr << e.what() << '\n';

        return 1;
    }

    return 0;
}