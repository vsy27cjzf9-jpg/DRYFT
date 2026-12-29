#ifndef DRYFT_RESERVATIONS_API_H
#define DRYFT_RESERVATIONS_API_H

#include "ClientsAPI.h"

#include "../src/data/repositories/ReservationRepository.h"
#include "../src/data/repositories/LocationRepository.h"

#include <limits>

inline int lireAgenceReservation(const std::string& valeur)
{
    auto id = lireIdClient(valeur);

    if (id > std::numeric_limits<int>::max())
        throw std::invalid_argument("Agence invalide");

    return static_cast<int>(id);
}

inline std::string erreurReservation(
    const std::exception& erreur
)
{
    std::string texte = erreur.what();

    if (texte.find("excl_reservations_chevauchement")
        != std::string::npos)
    {
        return "Ce vehicule est deja reserve pour cette periode.";
    }

    const char* erreurs[] = {
        "Vehicule indisponible",
        "Periode de reservation invalide",
        "Client inactif ou permis invalide",
        "Agence de depart invalide",
        "Agence de retour invalide",
        "Le vehicule ne se trouve pas dans cette agence"
    };

    for (const char* message : erreurs)
    {
        if (texte.find(message) != std::string::npos)
            return message;
    }

    return "Reservation refusee. Verifiez les dates, "
           "la disponibilite, l'eligibilite du client et vos droits.";
}


inline void enregistrerRoutesReservations(
    httplib::Server& serveur,
    const std::string& motDePasseBD
)
{
    // Page protegee

    serveur.Get("/reservations",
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
                ConnexionBD bd(ParametresBD{}, motDePasseBD);

                bd.executer(
                    "SELECT dryft.exiger_permission("
                    "$1, 'LOCATIONS_LECTURE')",
                    {jeton}
                );

                std::ifstream fichier(
                    "web/private/reservations.html",
                    std::ios::binary
                );

                if (!fichier)
                {
                    res.status = 500;
                    return;
                }

                std::ostringstream contenu;
                contenu << fichier.rdbuf();

                res.set_header("Cache-Control", "no-store");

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


    // Liste des reservations

    serveur.Get("/api/reservations",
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
                ConnexionBD bd(ParametresBD{}, motDePasseBD);

                ReservationRepository repo(bd);

                auto reservations = repo.listerTous(jeton);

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

                std::ostringstream json;

                json << "{\"peutGerer\":"
                     << (peutGerer ? "true" : "false")
                     << ",\"reservations\":[";

                bool premier = true;

                for (const auto& r : reservations)
                {
                    if (!premier)
                        json << ",";

                    premier = false;

                    json << "{\"id\":"
                         << jsonTexte(std::to_string(r.id))
                         << ",\"clientId\":"
                         << jsonTexte(std::to_string(r.clientId))
                         << ",\"vehiculeId\":"
                         << jsonTexte(std::to_string(r.vehiculeId))
                         << ",\"dateDebut\":"
                         << jsonTexte(r.dateDebut)
                         << ",\"dateFin\":"
                         << jsonTexte(r.dateFin)
                         << ",\"statut\":"
                         << jsonTexte(r.statut)
                         << ",\"agenceDepart\":"
                         << r.agenceDepartId
                         << ",\"agenceRetour\":"
                         << r.agenceRetourId
                         << ",\"tarif\":"
                         << r.tarif.tarifJournalier
                         << ",\"forfaitKm\":"
                         << r.tarif.forfaitKm
                         << "}";

                }

                json << "]}";

                res.set_header("Cache-Control", "no-store");
                res.set_content(json.str(), "application/json");
            }
            catch (const std::exception&)
            {
                reponseGestion(res, 403, "Acces refuse");
            }
        }
    );


    // Donnees du formulaire

    serveur.Get("/api/reservations/options",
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
                ConnexionBD bd(ParametresBD{}, motDePasseBD);

                bd.executer(
                    "SELECT dryft.exiger_permission("
                    "$1, 'LOCATIONS_GESTION')",
                    {jeton}
                );

                ClientRepository clientsRepo(bd);

                VehiculeRepository vehiculesRepo(bd, jeton);

                auto clients = clientsRepo.listerTous(jeton);
                auto vehicules = vehiculesRepo.listerTous();

                auto agences = bd.executer(
                    "SELECT id, nom, ville "
                    "FROM dryft.agences "
                    "WHERE actif = TRUE ORDER BY nom"
                );

                std::ostringstream json;

                json << "{\"clients\":[";

                bool premier = true;

                for (const auto& c : clients)
                {
                    if (!premier)
                        json << ",";

                    premier = false;

                    json << "{\"id\":"
                         << jsonTexte(std::to_string(c.id))
                         << ",\"nom\":"
                         << jsonTexte(c.prenom + " " + c.nom)
                         << ",\"actif\":"
                         << (c.actif ? "true" : "false")
                         << "}";
                }

                json << "],\"vehicules\":[";

                premier = true;

                for (const auto& v : vehicules)
                {
                    if (!premier)
                        json << ",";

                    premier = false;

                    auto tarif = v->getTarif();

                    json << "{\"id\":"
                         << jsonTexte(std::to_string(v->getId()))
                         << ",\"nom\":"
                         << jsonTexte(
                             v->getMarque() + " " + v->getModele()
                         )
                         << ",\"immatriculation\":"
                         << jsonTexte(v->getImmatriculation())
                         << ",\"agence\":"
                         << v->getAgenceId()
                         << ",\"statut\":"
                         << jsonTexte(statutTexte(v->getStatut()))
                         << ",\"tarif\":"
                         << tarif.tarifJournalier
                         << ",\"forfaitKm\":"
                         << tarif.forfaitKm
                         << "}";
                }

                json << "],\"agences\":[";

                for (int i = 0; i < PQntuples(agences.get()); ++i)
                {
                    if (i > 0)
                        json << ",";

                    json << "{\"id\":"
                         << jsonTexte(PQgetvalue(agences.get(), i, 0))
                         << ",\"nom\":"
                         << jsonTexte(PQgetvalue(agences.get(), i, 1))
                         << ",\"ville\":"
                         << jsonTexte(PQgetvalue(agences.get(), i, 2))
                         << "}";
                }

                json << "]}";

                res.set_header("Cache-Control", "no-store");
                res.set_content(json.str(), "application/json");
            }
            catch (const std::exception&)
            {
                reponseGestion(res, 403, "Options indisponibles");
            }
        }
    );


    // Operations de gestion

    auto operation =
        [motDePasseBD](
            const httplib::Request& req,
            httplib::Response& res,
            int action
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
                    if (p.second.find('\0') != std::string::npos)
                        throw std::invalid_argument(
                            "Parametre invalide"
                        );
                }

                ConnexionBD bd(ParametresBD{}, motDePasseBD);

                ReservationRepository repo(bd);

                if (action == 0)
                {
                    auto id = repo.creer(
                        jeton,

                        lireIdClient(
                            req.get_param_value("clientId")
                        ),

                        lireIdClient(
                            req.get_param_value("vehiculeId")
                        ),

                        req.get_param_value("dateDebut"),

                        req.get_param_value("dateFin"),

                        lireAgenceReservation(
                            req.get_param_value("agenceDepart")
                        ),

                        lireAgenceReservation(
                            req.get_param_value("agenceRetour")
                        )
                    );

                    reponseGestion(
                        res, 200,
                        "Reservation creee : #" +
                        std::to_string(id)
                    );
                }
                else if (action == 1)
                {
                    repo.annuler(
                        jeton,
                        lireIdClient(req.get_param_value("id"))
                    );

                    reponseGestion(
                        res, 200, "Reservation annulee."
                    );
                }
                else if (action == 2)
                {
                    LocationRepository locations(bd);

                    auto id = locations.preparer(
                        jeton,
                        lireIdClient(req.get_param_value("id"))
                    );

                    reponseGestion(
                        res, 200,
                        "Contrat prepare : #" +
                        std::to_string(id)
                    );
                }
            }
            catch (const std::exception& erreur)
            {
                reponseGestion(
                    res, 409, erreurReservation(erreur)
                );
            }
        };


    serveur.Post("/api/reservations/creer",
        [operation](const auto& req, auto& res)
        {
            operation(req, res, 0);
        }
    );

    serveur.Post("/api/reservations/annuler",
        [operation](const auto& req, auto& res)
        {
            operation(req, res, 1);
        }
    );

    serveur.Post("/api/reservations/preparer",
        [operation](const auto& req, auto& res)
        {
            operation(req, res, 2);
        }
    );
}

#endif
