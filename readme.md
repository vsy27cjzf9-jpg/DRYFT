# DRYFT

### Plateforme de gestion de flotte automobile et télématique embarquée

**3ème année d'ingénierie informatique | 2026-2027**

![C](https://img.shields.io/badge/C-Telemetry-blue)
![C++](https://img.shields.io/badge/C%2B%2B-17-blue)
![PostgreSQL](https://img.shields.io/badge/PostgreSQL-Database-4169E1)
![HTML](https://img.shields.io/badge/HTML5-Frontend-E34F26)
![CSS](https://img.shields.io/badge/CSS3-Design-1572B6)
![JavaScript](https://img.shields.io/badge/JavaScript-Frontend-F7DF1E)
![Status](https://img.shields.io/badge/Status-In%20Development-orange)

![Identité visuelle DRYFT](web/public/images/road.png)

## Présentation

DRYFT est une application web de gestion de location automobile
multi-agences, intégrant une architecture métier en C++,
une base de données PostgreSQL et un module de télématique en C.

La plateforme permet de centraliser les opérations liées aux véhicules,
aux agences, aux clients, aux réservations et aux contrats de location.

Elle associe une interface automobile moderne à des mécanismes
de gestion sécurisés, tout en préparant l'intégration complète
de la facturation, des paiements et de la télématique embarquée.

L'application est développée dans le cadre d'un projet académique
d'ingénierie informatique.

## Objectifs

- Centraliser la gestion de plusieurs agences automobiles.
- Automatiser le cycle de vie des locations.
- Optimiser la gestion des disponibilités.
- Calculer les tarifs et les suppléments kilométriques.
- Exploiter des données télématiques OBD et GPS simulées.
- Prévenir les conflits de réservation.
- Garantir la sécurité, l'intégrité et la traçabilité des données.
- Proposer une interface web moderne, ergonomique et responsive.

## Technologies utilisées

| Technologie | Utilisation |
|---|---|
| C | Décodage binaire, simulation et télématique |
| C++17 | Programmation orientée objet et logique métier |
| PostgreSQL | Base de données relationnelle |
| PL/pgSQL | Fonctions, contraintes et règles métier |
| libpq | Communication entre C++ et PostgreSQL |
| cpp-httplib | Serveur HTTP et API |
| HTML5 | Structure des interfaces web |
| CSS3 | Design, responsive et animations |
| JavaScript | Interactions, requêtes HTTP et visualisation |
| Git & GitHub | Gestion collaborative du code |
| UML | Conception et modélisation |
| VS Code | Environnement de développement |
| PowerShell | Scripts de compilation et de lancement |

## Architecture globale

DRYFT repose sur une architecture trois tiers.

```mermaid
flowchart TD
    A["Utilisateur"] --> B["Navigateur Web"]
    B --> C["Interface HTML / CSS / JavaScript"]
    C <-->|HTTP / JSON| D["Serveur HTTP C++"]
    D --> E["Logique métier C++"]
    E --> F["Repositories C++"]
    F <-->|libpq| G[("PostgreSQL")]
    E -.- H["Module télématique C"]
```

### 1. Couche présentation

- Interface web accessible depuis un navigateur.
- Page d'accueil et catalogue automobile.
- Authentification.
- Tableau de bord.
- Interfaces de gestion.

### 2. Couche métier

- Modèles orientés objet.
- Héritage et polymorphisme.
- Services métier.
- Calcul de la tarification.
- Gestion des réservations et des locations.
- Intégration du module télématique C.

### 3. Couche données

- Repository Pattern.
- Connexion PostgreSQL via libpq.
- Requêtes paramétrées.
- Fonctions SQL sécurisées.
- Transactions et contraintes d'intégrité.
- Journal d'audit.

## Structure du projet

```text
DRYFT/
├── database/
│   └── Scripts SQL et migrations
│
├── src/
│   ├── business/
│   │   ├── models/
│   │   └── services/
│   └── data/
│       ├── ConnexionBD.cpp
│       ├── ConnexionBD.h
│       └── repositories/
│
├── telemetry_c/
│   └── Module de télématique en C
│
├── tests/
│   └── Tests SQL, C et C++
│
├── tools/
│   └── Outils utilitaires
│
├── web/
│   ├── private/
│   │   ├── dashboard.html
│   │   ├── clients.html
│   │   ├── vehicules.html
│   │   ├── reservations.html
│   │   └── locations.html
│   │
│   ├── public/
│   │   ├── images/
│   │   ├── index.html
│   │   ├── login.html
│   │   ├── workspace.css
│   │   ├── workspace.js
│   │   └── Autres ressources CSS et JavaScript
│   │
│   ├── vendor/
│   │   └── httplib.h
│   ├── server.cpp
│   ├── build.ps1
│   └── run.ps1
│
├── .gitignore
└── readme.md
```

## Fonctionnalités développées

### Interface web

- Page d'accueil responsive.
- Catalogue automobile filtrable.
- Identité graphique DRYFT.
- Page de connexion personnalisée.
- Tableau de bord connecté à PostgreSQL.
- Indicateurs et graphiques de disponibilité.
- Menu latéral rétractable.
- Animations et transitions.
- Interface de gestion commune aux différents modules.

Le catalogue public présente les modèles de démonstration
et leurs tarifs de référence. Les disponibilités réelles
sont accessibles depuis l'espace de gestion authentifié.

Les images automobiles générées sont utilisées à titre illustratif.

### Authentification et sécurité

- Authentification des utilisateurs.
- Hachage des mots de passe.
- Gestion et révocation des sessions.
- Contrôle d'accès basé sur les rôles.
- Autorisations vérifiées côté serveur.
- Journalisation des opérations sensibles.

### Gestion des véhicules

- Consultation du parc automobile.
- Affichage sous forme de catalogue ou de tableau.
- Recherche par modèle, marque ou immatriculation.
- Filtrage par catégorie et statut.
- Ajout et modification des véhicules.
- Mise hors service.
- Contrôle du kilométrage.
- Affectation aux agences.
- Protection des véhicules engagés dans une location.

### Gestion des clients

- Création et modification des clients.
- Consultation et recherche.
- Désactivation des comptes clients.
- Vérification de la date de naissance.
- Contrôle de l'âge minimum selon la catégorie.
- Vérification de la validité du permis de conduire
  jusqu'à la fin de la location.

### Réservations

- Création des réservations.
- Sélection du client et du véhicule.
- Gestion des dates de départ et de retour.
- Choix des agences de départ et de retour.
- Vérification des disponibilités.
- Protection contre les doubles réservations.
- Annulation des réservations.
- Conversion en contrat de location.

### Contrats de location

- Préparation des contrats.
- Inspection du véhicule au départ.
- Enregistrement du kilométrage et du carburant.
- Démarrage de la location.
- Inspection du retour.
- Calcul de la distance parcourue.
- Clôture du contrat.
- Mise à jour de l'affectation et du statut du véhicule.

### Télématique embarquée

- Décodage des trames binaires OBD.
- Simulation des relevés des véhicules.
- Validation des données télématiques.
- Contrôle d'intégrité CRC.
- Intégration du module C avec C++.

L'intégration complète du format OBD final, des fichiers GPS CSV,
des alertes et de la télématique dans l'interface web reste à finaliser.

## Rôles et permissions

| Rôle | Responsabilité |
|---|---|
| ADMIN | Administration générale |
| AGENT_LOCATION | Gestion des clients, réservations et locations |
| RESPONSABLE_FLOTTE | Gestion du parc automobile |
| RESPONSABLE_AGENCE | Pilotage d'une agence et consultation de ses données |
| TECHNICIEN | Maintenance et télématique |
| CLIENT | Consultation de ses propres informations selon ses permissions |

Les permissions sont contrôlées côté serveur et dans PostgreSQL.

L'adaptation complète des interfaces à chaque rôle reste
à terminer.

## Tarification

| Catégorie | Prix / jour | Km inclus / jour | Km supplémentaire | Âge minimum |
|---|---:|---:|---:|---:|
| Économique | 250 DH | 300 km | 1,50 DH | 21 ans |
| SUV | 450 DH | 350 km | 2,50 DH | 23 ans |
| Premium | 850 DH | 400 km | 4,00 DH | 25 ans |

La tarification repose sur l'héritage et le polymorphisme en C++.

Les montants financiers sont représentés en centimes entiers
afin de limiter les erreurs d'arrondi.

## Base de données

La base de données PostgreSQL utilise le schéma `dryft`.

Principales entités :

- Utilisateurs
- Rôles
- Permissions
- Sessions d'authentification
- Agences
- Catégories de véhicules
- Véhicules
- Clients
- Réservations
- Locations
- Factures
- Paiements
- Maintenances
- Relevés télématiques
- Journal d'audit

Les scripts SQL sont organisés dans le dossier `database/`.

Les tables de facturation, de paiement et de maintenance sont
déjà présentes. Leur intégration complète à l'interface web
reste en cours de développement.

## Installation et lancement

### Prérequis

- Windows
- Visual Studio Code
- PowerShell
- Compilateur GCC/G++ compatible C++17
- PostgreSQL
- Bibliothèque libpq
- Git

Le projet est actuellement développé et testé avec
PostgreSQL 19 et MinGW-w64.

### 1. Cloner le dépôt

```bash
git clone https://github.com/vsy27cjzf9-jpg/DRYFT.git
cd DRYFT
git switch feature/ihm-web
```

### 2. Configurer PostgreSQL

La configuration utilisée en développement est :

| Paramètre | Valeur |
|---|---|
| Hôte | localhost |
| Port | 5432 |
| Base de données | dryft_db |
| Schéma | dryft |
| Utilisateur applicatif | dryft_app |

Pour une nouvelle installation, préparer la base et l'utilisateur
applicatif, puis appliquer les scripts du dossier `database/`
selon leur ordre et leurs prérequis.

Ne pas réexécuter aveuglément les scripts d'initialisation
sur une base contenant déjà des données.

Les mots de passe doivent être configurés localement et ne
doivent jamais être publiés sur GitHub.

### 3. Compiler le serveur web

Depuis la racine du projet, dans PowerShell :

```powershell
.\web\build.ps1
```

Adapter les chemins du compilateur G++ et de l'installation
PostgreSQL dans `web/build.ps1` si nécessaire.

### 4. Démarrer l'application

```powershell
.\web\run.ps1
```

Le script demande le mot de passe PostgreSQL de l'utilisateur
applicatif `dryft_app`.

### 5. Accéder à l'application

Ouvrir dans un navigateur :

```text
http://localhost:8080
```

Principales routes :

| Route | Interface |
|---|---|
| `/` | Page d'accueil |
| `/login.html` | Authentification |
| `/dashboard` | Tableau de bord |
| `/vehicules` | Gestion de la flotte |
| `/clients` | Gestion des clients |
| `/reservations` | Réservations |
| `/locations` | Contrats de location |

Les pages de gestion nécessitent une session valide.

Le serveur est prévu pour une utilisation locale en développement.
Il n'est pas encore configuré pour un déploiement public sécurisé.

## État d'avancement

### Réalisé

- [x] Conception de la base de données PostgreSQL
- [x] Contraintes d'intégrité SQL
- [x] Connexion C++ / PostgreSQL
- [x] Repository Pattern
- [x] Héritage et polymorphisme des véhicules
- [x] Tarification kilométrique finale
- [x] Authentification et sessions
- [x] Gestion des rôles et permissions
- [x] Rôle Responsable d'agence
- [x] Isolation des données par agence
- [x] Gestion des véhicules
- [x] Gestion des clients
- [x] Contrôle de l'âge et de la validité du permis
- [x] Gestion des réservations
- [x] Cycle de départ et de retour des véhicules
- [x] Journal d'audit
- [x] Module télématique C initial
- [x] Intégration C/C++
- [x] Serveur HTTP et API C++
- [x] Interface web
- [x] Page d'accueil et catalogue
- [x] Page de connexion
- [x] Tableau de bord de base
- [x] Interfaces de gestion
- [x] Menu latéral rétractable

### En cours et à développer

- [ ] Validation de l'ancienneté du permis selon la règle finale
- [ ] Intégration complète du nouveau format OBD
- [ ] Importation GPS CSV et OBD BIN
- [ ] Intégration C++ et web de la facturation
- [ ] Gestion complète des paiements et remboursements
- [ ] Module de maintenance et alertes
- [ ] Interface de télématique embarquée
- [ ] Administration des utilisateurs
- [ ] Tableaux de bord adaptés aux rôles et aux agences
- [ ] Rapports et statistiques avancées
- [ ] Portabilité des scripts de compilation
- [ ] Tests d'intégration finale
- [ ] Documentation technique finale

## Tests réalisés

| Suite de tests | Résultat obtenu |
|---|---:|
| Intégrité PostgreSQL | 10/10 |
| Simulation OBD | 6/6 trames valides |
| Validation télématique initiale | 20/20 |
| Intégration C/C++ | 4/4 |
| Authentification et sessions | 9/9 |
| Rôles et permissions | 10/10 |
| Gestion des clients | 7/7 |
| Gestion des véhicules SQL | 10/10 |
| Repository des véhicules sécurisé | 5/5 |
| Réservations et locations | 12/12 |
| Isolation des responsables d'agence | 6/6 |
| Tableau de bord par agence | 6/6 |
| Contrôle de l'éligibilité des clients | 12/12 |
| Tarification finale | Validée |

Des tests manuels ont également été effectués sur les interfaces
web, notamment la connexion, la gestion du parc,
la création des réservations et la clôture des locations.

Ces résultats correspondent aux suites exécutées pendant
le développement. La validation finale de l'ensemble
de l'application reste à effectuer.

## Sécurité

- Role-Based Access Control (RBAC).
- Requêtes SQL paramétrées.
- Hachage des mots de passe.
- Sessions révocables.
- Cookies de session HttpOnly.
- Contrôle d'accès côté serveur.
- Isolation des données par agence.
- Restriction des accès directs aux tables sensibles.
- Journal d'audit protégé.
- Transactions et contraintes d'intégrité.
- Protection des identifiants confidentiels avec `.gitignore`.

## Équipe et répartition des tâches

| Membre | Responsabilité principale |
|---|---|
| Yahya Sanbati | PostgreSQL, architecture des données et repositories |
| Omar Mokhtar | Logique métier C++, POO et facturation |
| Abdelqodous Hoummane | Module C et télématique embarquée |
| Hiba Sabri | Interface web, intégration, tests et documentation |

Le développement, les tests et l'intégration sont réalisés
de manière collaborative.

## Organisation GitHub

| Branche | Description |
|---|---|
| main | Version stable du projet |
| develop | Intégration collective |
| feature/database | Base de données |
| feature/business | Logique métier C++ |
| feature/telemetry | Module C et télématique |
| feature/ihm-web | Serveur web et interface utilisateur |
| feature/* | Développement des nouvelles fonctionnalités |
| fix/* | Corrections et adaptations |

Les fonctionnalités sont développées sur des branches dédiées
puis intégrées au moyen de Pull Requests après validation.

Les exécutables, fichiers temporaires, identifiants et sauvegardes
confidentielles ne doivent pas être versionnés.

## Perspectives d'évolution

- Portail client complet.
- Version mobile dédiée.
- Intégration de véritables dispositifs OBD-II.
- Suivi GPS en temps réel.
- Maintenance prédictive.
- Analyse avancée des performances de la flotte.

Ces fonctionnalités constituent des perspectives d'évolution
au-delà de la version académique actuelle.

---

**DRYFT — Projet académique en cours de développement | 2026-2027**