# DRYFT

**Plateforme de gestion de flotte automobile et de location, avec un module de télématique simulée.**

DRYFT vise à centraliser les opérations d'une entreprise de location de véhicules : gestion des agences, des clients et de la flotte, réservations, départs et retours, facturation, maintenance et suivi télématique. Le projet met l'accent sur la cohérence des opérations, la traçabilité et la séparation des responsabilités entre les composants.

> **Périmètre télématique :** les données GPS et OBD sont simulées ou importées depuis des fichiers. Le projet ne se connecte pas à un véhicule ni à un équipement IoT réel.

## Architecture

L'architecture cible sépare l'interface, le métier, la persistance et le décodage des données télématiques :

```text
┌───────────────────────────────────────────────┐
│ Présentation desktop — VCL / C++Builder       │
│ Couche cible; ses sources UI ne figurent pas  │
│ dans l'état actuel de ce dépôt.               │
└───────────────────────┬───────────────────────┘
                        │
┌───────────────────────▼───────────────────────┐
│ Métier C++                                     │
│ Modèles, services d'authentification et       │
│ télématique, règles applicatives             │
└───────────────────────┬───────────────────────┘
                        │
┌───────────────────────▼───────────────────────┐
│ Accès aux données C++ / libpq                 │
│ Connexion PostgreSQL et repositories         │
└───────────────────────┬───────────────────────┘
                        │
┌───────────────────────▼───────────────────────┐
│ PostgreSQL                                    │
│ Schéma, contraintes, fonctions et triggers    │
└───────────────────────────────────────────────┘

Fichiers télématiques → décodeur C → modèles/services C++
```

### Responsabilités des composants

- **Présentation** — l'interface Windows VCL est prévue par le cahier des charges. Aucun code d'interface VCL n'est actuellement présent dans ce dépôt.
- **Métier C++** (`src/business/`) — regroupe les modèles métier et des services tels que l'authentification et le décodage/simulation télématique. Les services sont séparés des détails de persistance.
- **Accès aux données** (`src/data/`) — fournit la connexion PostgreSQL via `libpq` et des repositories pour les utilisateurs, les permissions, les clients, les véhicules, les réservations et les locations.
- **Base de données** (`database/`) — contient les scripts SQL du schéma `dryft`, notamment les domaines flotte, clients, réservations, locations, facturation, maintenance, télématique, sessions et audit. Les contraintes, fonctions et triggers contribuent à faire respecter les règles d'intégrité côté base.
- **Télématique C** (`telemetry_c/`) — expose une interface C pour valider et décoder des trames binaires et pour simuler des données. Le code C++ définit également les modèles et le service télématiques.

Cette séparation permet de tester les règles métier indépendamment de l'interface et de centraliser les garanties de cohérence des données dans PostgreSQL.

## Fonctionnalités couvertes par le modèle

- Gestion des agences, catégories, véhicules et clients.
- Réservations et cycle de vie des locations.
- Facturation, paiements et règles tarifaires liées au kilométrage.
- Authentification, sessions et contrôle d'accès par rôles et permissions (RBAC).
- Maintenance et journalisation des opérations.
- Décodage et validation des données télématiques simulées, notamment les trames OBD.

Le dépôt contient des scripts de base de données et des modules/tests associés à ces domaines. La présence d'un schéma ou d'un script ne signifie pas nécessairement que le parcours fonctionnel complet est déjà intégré à une interface utilisateur.

## Technologies

- **C99** pour le traitement bas niveau des trames télématiques.
- **C++17** pour les modèles, services et repositories.
- **PostgreSQL 15+** pour le stockage relationnel et les règles d'intégrité.
- **libpq** pour la connexion PostgreSQL depuis le code C++.
- **Embarcadero C++Builder / VCL** prévu pour l'application desktop Windows.

## Organisation du dépôt

```text
database/       Schéma, fonctions, triggers et scripts SQL
docx/           Cahier des charges (DOCX et PDF)
src/
  business/     Modèles et services C++
  data/         Connexion PostgreSQL et repositories
telemetry_c/    Décodeur et simulateur télématiques en C
tests/          Tests SQL, C et C++
tools/          Outils d'administration
```

## État et exécution

Le dépôt fournit les scripts SQL, les modules C/C++ et des fichiers de tests, mais ne contient pas encore de configuration de build ou de commande d'exécution unifiée. La compilation et l'exécution des tests nécessitent donc un environnement configuré avec les compilateurs et dépendances appropriés, ainsi qu'une instance PostgreSQL pour les tests qui l'utilisent.

Avant de lancer des scripts SQL, vérifiez leur ordre et les paramètres de connexion dans votre environnement. N'ajoutez pas de mots de passe ou de fichiers de configuration locaux au dépôt.

## Documentation

Le cahier des charges technique et fonctionnel est disponible dans [`docx/`](docx/), en formats DOCX et PDF.
