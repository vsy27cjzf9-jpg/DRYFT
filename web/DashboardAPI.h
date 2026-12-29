#ifndef DRYFT_DASHBOARD_API_H
#define DRYFT_DASHBOARD_API_H

#include "vendor/httplib.h"

#include "../src/data/ConnexionBD.h"
#include "../src/data/repositories/VehiculeRepository.h"
#include "../src/data/repositories/UtilisateurRepository.h"

#include <string>
#include <fstream>
#include <sstream>
#include <algorithm>

inline std::string lireJeton(
    const httplib::Request& req
) {
    std::istringstream cookies(
        req.get_header_value("Cookie")
    );

    std::string element;

    while (std::getline(cookies, element, ';')) {

        auto debut = element.find_first_not_of(" \t");

        if (debut == std::string::npos)
            continue;

        element.erase(0, debut);

        const std::string prefixe = "dryft_session=";

        if (element.compare(
                0, prefixe.size(), prefixe
            ) != 0)
            continue;

        std::string jeton =
            element.substr(prefixe.size());

        if (jeton.size() != 64)
            return {};

        bool valide = std::all_of(
            jeton.begin(),
            jeton.end(),
            [](char c) {
                return (c >= '0' && c <= '9') ||
                       (c >= 'a' && c <= 'f');
            }
        );

        return valide ? jeton : std::string{};
    }

    return {};
}


inline void enregistrerRoutesDashboard(
    httplib::Server& serveur,
    const std::string& motDePasseBD
) {

    // PAGE PROTEGEE

    serveur.Get("/dashboard",
        [motDePasseBD](
            const httplib::Request& req,
            httplib::Response& res
        ) {
            res.set_header(
                "Cache-Control", "no-store"
            );

            std::string jeton = lireJeton(req);

            if (jeton.empty()) {

                res.set_redirect("/login.html");
                return;
            }

            try {

                ConnexionBD bd(
                    ParametresBD{},
                    motDePasseBD
                );

                VehiculeRepository repository(
                    bd, jeton
                );

                // Verification des droits via PostgreSQL.
                repository.listerTous();

                std::ifstream fichier(
                    "web/private/dashboard.html",
                    std::ios::binary
                );

                if (!fichier) {

                    res.status = 500;

                    res.set_content(
                        "Dashboard introuvable",
                        "text/plain"
                    );

                    return;
                }

                std::ostringstream contenu;
                contenu << fichier.rdbuf();

                res.set_content(
                    contenu.str(),
                    "text/html; charset=UTF-8"
                );

            } catch (const std::exception&) {

                res.set_redirect(
                    "/login.html?acces=refuse"
                );
            }
        }
    );


    // STATISTIQUES DE LA FLOTTE

    serveur.Get("/api/dashboard",
        [motDePasseBD](
            const httplib::Request& req,
            httplib::Response& res
        ) {
            res.set_header(
                "Cache-Control", "no-store"
            );

            std::string jeton = lireJeton(req);

            if (jeton.empty()) {

                res.status = 401;

                res.set_content(
                    R"({"message":"Session requise"})",
                    "application/json"
                );

                return;
            }

            try {

                ConnexionBD bd(
                    ParametresBD{},
                    motDePasseBD
                );

                VehiculeRepository repository(
                    bd, jeton
                );

                auto flotte = repository.listerTous();

                int total = 0;
                int disponibles = 0;
                int reserves = 0;
                int enLocation = 0;
                int maintenance = 0;
                int horsService = 0;

                for (const auto& vehicule : flotte) {

                    ++total;

                    switch (vehicule->getStatut()) {

                        case StatutVehicule::DISPONIBLE:
                            ++disponibles;
                            break;

                        case StatutVehicule::RESERVE:
                            ++reserves;
                            break;

                        case StatutVehicule::EN_LOCATION:
                            ++enLocation;
                            break;

                        case StatutVehicule::MAINTENANCE:
                            ++maintenance;
                            break;

                        case StatutVehicule::HORS_SERVICE:
                            ++horsService;
                            break;
                    }
                }

                std::ostringstream json;

                json << "{"
                     << "\"total\":" << total << ","
                     << "\"disponibles\":" << disponibles << ","
                     << "\"reserves\":" << reserves << ","
                     << "\"enLocation\":" << enLocation << ","
                     << "\"maintenance\":" << maintenance << ","
                     << "\"horsService\":" << horsService
                     << "}";

                res.set_content(
                    json.str(),
                    "application/json"
                );

            } catch (const std::exception&) {

                res.status = 403;

                res.set_content(
                    R"({"message":"Acces aux donnees impossible"})",
                    "application/json"
                );
            }
        }
    );


    // DECONNEXION ET REVOCATION

    serveur.Post("/api/auth/deconnexion",
        [motDePasseBD](
            const httplib::Request& req,
            httplib::Response& res
        ) {
            std::string origine =
                req.get_header_value("Origin");

            if (origine != "http://localhost:8080" &&
                origine != "http://127.0.0.1:8080") {

                res.status = 403;
                return;
            }

            try {

                std::string jeton = lireJeton(req);

                if (!jeton.empty()) {

                    ConnexionBD bd(
                        ParametresBD{},
                        motDePasseBD
                    );

                    UtilisateurRepository repository(bd);

                    repository.fermerSession(jeton);
                }

                res.set_header(
                    "Set-Cookie",
                    "dryft_session=; Max-Age=0; "
                    "HttpOnly; SameSite=Strict; Path=/"
                );

                res.set_content(
                    R"({"message":"Deconnexion reussie"})",
                    "application/json"
                );

            } catch (const std::exception&) {

                res.status = 500;

                res.set_content(
                    R"({"message":"Erreur de deconnexion"})",
                    "application/json"
                );
            }
        }
    );
}

#endif