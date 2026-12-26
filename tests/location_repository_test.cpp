#include <iostream>
#include <string>
#include <optional>
#include <stdexcept>
#include <chrono>
#include <thread>
#include <conio.h>

#include "../src/data/ConnexionBD.h"

#include "../src/data/repositories/UtilisateurRepository.h"
#include "../src/data/repositories/ClientRepository.h"
#include "../src/data/repositories/VehiculeRepository.h"
#include "../src/data/repositories/ReservationRepository.h"
#include "../src/data/repositories/LocationRepository.h"

#include "../src/business/services/ServiceAuth.h"

std::string lireMotDePasse(const std::string& message)
{
    std::cout << message << std::flush;

    std::string motDePasse;

    while (true)
    {
        int c = _getch();

        if (c == 13)
            break;

        if (c == 8)
        {
            if (!motDePasse.empty())
                motDePasse.pop_back();
        }
        else if (c == 0 || c == 224)
        {
            _getch();
        }
        else if (c >= 32)
        {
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

        if (condition)
        {
            ++reussis;
            std::cout << "[PASS] " << nom << '\n';
        }
        else
        {
            std::cout << "[FAIL] " << nom << '\n';
        }
    };

    try
    {
        std::cout << "DRYFT - TESTS DE LOCATION\n";
        std::cout << "============================\n\n";

        ParametresBD parametres;

        ConnexionBD bd(
            parametres,
            lireMotDePasse("Mot de passe dryft_app : ")
        );

        UtilisateurRepository utilisateurs(bd);
        ClientRepository clients(bd);
        ReservationRepository reservations(bd);
        LocationRepository locations(bd);

        ServiceAuth auth(utilisateurs);

        auto session = auth.connecter(
            "admin@dryft.local",
            lireMotDePasse(
                "Mot de passe administrateur DRYFT : "
            )
        );

        if (!session)
        {
            throw std::runtime_error(
                "Authentification refusee"
            );
        }

        const std::string jeton = session->jetonSession;

        // Repository securise par session
        VehiculeRepository vehicules(bd, jeton);

        auto chercherReservation =
            [&](std::int64_t id)
                -> std::optional<ReservationPersistante>
        {
            for (const auto& r : reservations.listerTous(jeton))
            {
                if (r.id == id)
                    return r;
            }

            return std::nullopt;
        };

        auto chercherLocation =
            [&](std::int64_t id)
                -> std::optional<LocationPersistante>
        {
            for (const auto& l : locations.listerToutes(jeton))
            {
                if (l.id == id)
                    return l;
            }

            return std::nullopt;
        };

        // Isolation des operations qui doivent echouer

        auto operationRefusee =
            [&](auto operation, const std::string& attendu)
        {
            bd.executer("SAVEPOINT test_refus");

            bool refusee = false;

            try
            {
                operation();
            }
            catch (const std::exception& e)
            {
                refusee =
                    attendu.empty() ||
                    std::string(e.what()).find(attendu)
                        != std::string::npos;
            }

            bd.executer(
                "ROLLBACK TO SAVEPOINT test_refus"
            );

            bd.executer(
                "RELEASE SAVEPOINT test_refus"
            );

            return refusee;
        };

        bd.executer("BEGIN");

        std::int64_t reservationId = 0;
        std::int64_t vehiculeId = 0;

        int agenceDepart = 0;
        int agenceRetour = 0;
        int kmDepart = 0;

        try
        {
            // Selection de deux agences differentes

            auto flotte = vehicules.listerDisponibles();

            if (flotte.empty())
            {
                throw std::runtime_error(
                    "Aucun vehicule disponible"
                );
            }

            const Vehicule* vehicule =
                flotte.front().get();

            vehiculeId = vehicule->getId();
            agenceDepart = vehicule->getAgenceId();
            kmDepart = vehicule->getKilometrage();

            // Tarification dynamique selon la categorie

            const TarifCategorie tarifAttendu =
                vehicule->getTarif();

            for (const auto& v : flotte)
            {
                if (v->getAgenceId() != agenceDepart)
                {
                    agenceRetour = v->getAgenceId();
                    break;
                }
            }

            if (agenceRetour == 0)
            {
                throw std::runtime_error(
                    "Deux agences sont necessaires"
                );
            }

            // Client temporaire

            std::string suffixe = std::to_string(
                std::chrono::duration_cast<
                    std::chrono::milliseconds
                >(
                    std::chrono::system_clock::now()
                        .time_since_epoch()
                ).count()
            );

            Client client{};

            client.nom = "Integration";
            client.prenom = "DRYFT";
            client.cin = "TST" + suffixe;
            client.numeroPermis = "PER" + suffixe;
            client.dateExpirationPermis = "2035-12-31";
            client.dateNaissance = "1990-01-01";
            client.telephone = "0600000000";

            std::int64_t clientId = clients.ajouter(
                jeton,
                client
            );

            verifier(
                "Creation client temporaire",
                clientId > 0
            );

            // Dates proches de l'heure du serveur

            auto dates = bd.executer(
                "SELECT "
                "clock_timestamp() + interval '8 seconds', "
                "clock_timestamp() + interval '2 days'"
            );

            std::string debut =
                PQgetvalue(dates.get(), 0, 0);

            std::string fin =
                PQgetvalue(dates.get(), 0, 1);

            // Reservation multi-agences

            reservationId = reservations.creer(
                jeton,
                clientId,
                vehiculeId,
                debut,
                fin,
                agenceDepart,
                agenceRetour
            );

            auto reservation =
                chercherReservation(reservationId);

            verifier(
                "Reservation multi-agences et tarif dynamique",
                reservation &&
                reservation->agenceDepartId == agenceDepart &&
                reservation->agenceRetourId == agenceRetour &&
                reservation->tarif.forfaitKm ==
                    tarifAttendu.forfaitKm &&
                reservation->tarif.tarifJournalier ==
                    tarifAttendu.tarifJournalier &&
                reservation->tarif.prixKmSupplementaire ==
                    tarifAttendu.prixKmSupplementaire
            );

            // Conflit de reservation

            verifier(
                "Double reservation refusee",
                operationRefusee(
                    [&]()
                    {
                        reservations.creer(
                            jeton,
                            clientId,
                            vehiculeId,
                            debut,
                            fin,
                            agenceDepart,
                            agenceRetour
                        );
                    },
                    "excl_reservations_chevauchement"
                )
            );

            // Preparation du contrat

            std::int64_t locationId = locations.preparer(
                jeton,
                reservationId
            );

            auto location =
                chercherLocation(locationId);

            auto reservationConvertie =
                chercherReservation(reservationId);

            verifier(
                "Contrat prepare et reservation convertie",
                location &&
                reservation &&
                reservationConvertie &&
                location->statut == "PREPAREE" &&
                reservationConvertie->statut == "CONVERTIE" &&
                location->tarif.forfaitKm ==
                    tarifAttendu.forfaitKm &&
                location->tarif.tarifJournalier ==
                    reservation->tarif.tarifJournalier &&
                location->tarif.prixKmSupplementaire ==
                    reservation->tarif.prixKmSupplementaire
            );

            // Attendre le debut de la reservation

            std::this_thread::sleep_for(
                std::chrono::seconds(9)
            );

            verifier(
                "Carburant invalide refuse",
                operationRefusee(
                    [&]()
                    {
                        locations.demarrer(
                            jeton,
                            locationId,
                            kmDepart,
                            "101",
                            "BON_ETAT"
                        );
                    },
                    "Niveau de carburant invalide"
                )
            );

            // Depart du vehicule

            locations.demarrer(
                jeton,
                locationId,
                kmDepart,
                "80.00",
                "BON_ETAT"
            );

            location =
                chercherLocation(locationId);

            verifier(
                "Depart et inspection enregistres",
                location &&
                location->statut == "ACTIVE" &&
                location->kmDepart.value_or(-1) == kmDepart &&
                location->carburantDepart.value_or("") ==
                    "80.00"
            );

            auto vehiculeActif =
                vehicules.trouverParId(vehiculeId);

            verifier(
                "Vehicule en location",
                vehiculeActif &&
                vehiculeActif->getStatut() ==
                    StatutVehicule::EN_LOCATION
            );

            // Retour avec kilometrage incorrect

            verifier(
                "Kilometrage de retour invalide refuse",
                operationRefusee(
                    [&]()
                    {
                        locations.cloturer(
                            jeton,
                            locationId,
                            kmDepart - 1,
                            "50",
                            "BON_ETAT"
                        );
                    },
                    "Kilometrage de retour invalide"
                )
            );

            // Retour avec dommages majeurs

            locations.cloturer(
                jeton,
                locationId,
                kmDepart + 350,
                "45.00",
                "DOMMAGES_MAJEURS",
                std::string("Inspection de test")
            );

            location =
                chercherLocation(locationId);

            verifier(
                "Cloture et inspection de retour",
                location &&
                location->statut == "CLOTUREE" &&
                location->kmRetour.value_or(-1) ==
                    kmDepart + 350
            );

            auto vehiculeRetour =
                vehicules.trouverParId(vehiculeId);

            verifier(
                "Transfert agence et mise hors service",
                vehiculeRetour &&
                vehiculeRetour->getAgenceId() == agenceRetour &&
                vehiculeRetour->getKilometrage() ==
                    kmDepart + 350 &&
                vehiculeRetour->getStatut() ==
                    StatutVehicule::HORS_SERVICE
            );

            // Controle des autorisations

            verifier(
                "Acces sans session valide refuse",
                operationRefusee(
                    [&]()
                    {
                        locations.listerToutes(
                            "jeton-invalide"
                        );
                    },
                    ""
                )
            );

            // Annulation des modifications

            bd.executer("ROLLBACK");
        }

        catch (...)
        {
            bd.executer("ROLLBACK");
            auth.deconnecter(*session);
            throw;
        }

        auto vehiculeRestaure =
            vehicules.trouverParId(vehiculeId);

        verifier(
            "Restauration des donnees apres rollback",
            !chercherReservation(reservationId) &&
            vehiculeRestaure &&
            vehiculeRestaure->getAgenceId() == agenceDepart &&
            vehiculeRestaure->getKilometrage() == kmDepart &&
            vehiculeRestaure->getStatut() ==
                StatutVehicule::DISPONIBLE
        );

        auth.deconnecter(*session);

        std::cout << "\n============================\n";

        std::cout << "RESULTAT : "
                  << reussis << "/" << total
                  << " TESTS PASSED\n";

        return reussis == total ? 0 : 1;
    }

    catch (const std::exception& e)
    {
        std::cerr << "[ERREUR] "
                  << e.what() << '\n';

        return 1;
    }
}