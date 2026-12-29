#ifndef DRYFT_LOCATIONS_API_H
#define DRYFT_LOCATIONS_API_H

#include "ReservationsAPI.h"
#include <unordered_map>

inline std::string jsonKm(
    const std::optional<int>& valeur
)
{
    return valeur
        ? std::to_string(*valeur)
        : "null";
}

inline int lireKmLocation(
    const std::string& texte
)
{
    std::size_t position = 0;

    long long km = std::stoll(texte, &position);

    if (position != texte.size()
        || km < 0
        || km > std::numeric_limits<int>::max())
    {
        throw std::invalid_argument(
            "Kilometrage invalide"
        );
    }

    return static_cast<int>(km);
}

inline std::string erreurLocation(
    const std::exception& erreur
)
{
    std::string texte = erreur.what();

    const char* messages[] = {
        "Kilometrage invalide",
        "Carburant invalide",
        "Vehicule indisponible",
        "Location introuvable",
        "Ce vehicule est actuellement en maintenance"
    };

    for (const char* message : messages)
    {
        if (texte.find(message) != std::string::npos)
            return message;
    }

    return "Operation refusee. Verifiez le kilometrage, "
           "le carburant, le statut et vos droits.";
}


inline void enregistrerRoutesLocations(
    httplib::Server& serveur,
    const std::string& motDePasseBD
)
{
    // Page protegee

    serveur.Get("/locations",
        [motDePasseBD](
            const httplib::Request& req,
            httplib::Response& res
        )
        {
            auto jeton = lireJeton(req);

            if (jeton.empty())
            {
                res.set_redirect("/login.html");
                return;
            }

            try
            {
                ConnexionBD bd(
                    ParametresBD{},
                    motDePasseBD
                );

                bd.executer(
                    "SELECT dryft.exiger_permission("
                    "$1, 'LOCATIONS_LECTURE')",
                    {jeton}
                );

                std::ifstream fichier(
                    "web/private/locations.html",
                    std::ios::binary
                );

                if (!fichier)
                {
                    res.status = 500;
                    return;
                }

                std::ostringstream contenu;
                contenu << fichier.rdbuf();

                res.set_header(
                    "Cache-Control", "no-store"
                );

                res.set_content(
                    contenu.str(),
                    "text/html; charset=UTF-8"
                );
            }
            catch (const std::exception&)
            {
                reponseGestion(res, 403, "Acces refuse");
            }
        }
    );


    // Liste des contrats

    serveur.Get("/api/locations",
        [motDePasseBD](
            const httplib::Request& req,
            httplib::Response& res
        )
        {
            auto jeton = lireJeton(req);

            if (jeton.empty())
            {
                reponseGestion(res, 401, "Session requise");
                return;
            }

            try
            {
                ConnexionBD bd(
                    ParametresBD{},
                    motDePasseBD
                );

                LocationRepository repo(bd);

                auto locations = repo.listerToutes(jeton);

                bool peutGerer = false;

                try
                {
                    bd.executer(
                        "SELECT dryft.exiger_permission("
                        "$1, 'LOCATIONS_GESTION')",
                        {jeton}
                    );

                    peutGerer = true;
                }
                catch (const std::exception&)
                {
                }

                std::unordered_map<
                    std::int64_t,
                    std::string
                > nomsVehicules;

                try
                {
                    VehiculeRepository flotte(bd, jeton);

                    for (const auto& v : flotte.listerTous())
                    {
                        nomsVehicules[v->getId()] =
                            v->getMarque() + " " +
                            v->getModele();
                    }
                }
                catch (const std::exception&)
                {
                }

                std::ostringstream json;

                json << "{\"peutGerer\":"
                     << (peutGerer ? "true" : "false")
                     << ",\"locations\":[";

                bool premier = true;

                for (const auto& l : locations)
                {
                    if (!premier)
                        json << ",";

                    premier = false;

                    auto it = nomsVehicules.find(l.vehiculeId);

                    std::string nom =
                        it != nomsVehicules.end()
                        ? it->second
                        : "Vehicule #" +
                          std::to_string(l.vehiculeId);

                    json << "{\"id\":"
                         << jsonTexte(std::to_string(l.id))

                         << ",\"numeroContrat\":"
                         << jsonTexte(l.numeroContrat)

                         << ",\"reservationId\":"
                         << jsonTexte(
                             std::to_string(l.reservationId)
                         )

                         << ",\"vehicule\":"
                         << jsonTexte(nom)

                         << ",\"statut\":"
                         << jsonTexte(l.statut)

                         << ",\"dateDepart\":"
                         << jsonChampClient(l.dateDepart)

                         << ",\"dateRetour\":"
                         << jsonChampClient(l.dateRetour)

                         << ",\"kmDepart\":"
                         << jsonKm(l.kmDepart)

                         << ",\"kmRetour\":"
                         << jsonKm(l.kmRetour)

                         << ",\"carburantDepart\":"
                         << jsonChampClient(l.carburantDepart)

                         << ",\"carburantRetour\":"
                         << jsonChampClient(l.carburantRetour)

                         << ",\"etatDepart\":"
                         << jsonChampClient(l.etatDepart)

                         << ",\"etatRetour\":"
                         << jsonChampClient(l.etatRetour)

                         << ",\"observationsDepart\":"
                         << jsonChampClient(l.observationsDepart)

                         << ",\"observationsRetour\":"
                         << jsonChampClient(l.observationsRetour)

                         << ",\"tarif\":"
                         << l.tarif.tarifJournalier

                         << ",\"forfaitKm\":"
                         << l.tarif.forfaitKm

                         << "}";
                }

                json << "]}";

                res.set_header(
                    "Cache-Control", "no-store"
                );

                res.set_content(
                    json.str(), "application/json"
                );
            }
            catch (const std::exception&)
            {
                reponseGestion(res, 403, "Acces refuse");
            }
        }
    );


    // Depart et retour

    auto inspection =
        [motDePasseBD](
            const httplib::Request& req,
            httplib::Response& res,
            bool retour
        )
        {
            if (!origineGestionValide(req))
            {
                reponseGestion(res, 403, "Origine refusee");
                return;
            }

            auto jeton = lireJeton(req);

            if (jeton.empty())
            {
                reponseGestion(res, 401, "Session requise");
                return;
            }

            try
            {
                for (const auto& p : req.params)
                {
                    if (p.second.find('\0')
                        != std::string::npos)
                    {
                        throw std::invalid_argument(
                            "Parametre invalide"
                        );
                    }
                }

                ConnexionBD bd(
                    ParametresBD{},
                    motDePasseBD
                );

                LocationRepository repo(bd);

                auto id = lireIdClient(
                    req.get_param_value("id")
                );

                int km = lireKmLocation(
                    req.get_param_value("kilometrage")
                );

                auto carburant =
                    req.get_param_value("carburant");

                auto etat =
                    req.get_param_value("etat");

                auto observations = optionClient(
                    req.get_param_value("observations")
                );

                if (retour)
                {
                    repo.cloturer(
                        jeton,
                        id,
                        km,
                        carburant,
                        etat,
                        observations
                    );

                    reponseGestion(
                        res, 200,
                        "Location cloturee avec succes."
                    );
                }
                else
                {
                    repo.demarrer(
                        jeton,
                        id,
                        km,
                        carburant,
                        etat,
                        observations
                    );

                    reponseGestion(
                        res, 200,
                        "Depart enregistre. Location active."
                    );
                }
            }
            catch (const std::exception& erreur)
            {
                reponseGestion(
                    res, 409, erreurLocation(erreur)
                );
            }
        };


    serveur.Post("/api/locations/demarrer",
        [inspection](const auto& req, auto& res)
        {
            inspection(req, res, false);
        }
    );

    serveur.Post("/api/locations/cloturer",
        [inspection](const auto& req, auto& res)
        {
            inspection(req, res, true);
        }
    );
}

#endif