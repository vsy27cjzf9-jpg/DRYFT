BEGIN;

-- Role interne avec des droits minimaux

CREATE ROLE dryft_eligibilite_owner
NOLOGIN NOINHERIT;

GRANT USAGE ON SCHEMA dryft
TO dryft_eligibilite_owner;

GRANT SELECT (
    id,
    date_naissance,
    date_expiration_permis,
    actif
)
ON dryft.clients
TO dryft_eligibilite_owner;

GRANT SELECT (
    id,
    categorie_id
)
ON dryft.vehicules
TO dryft_eligibilite_owner;

GRANT SELECT (
    id,
    code,
    age_minimum
)
ON dryft.categories_vehicules
TO dryft_eligibilite_owner;


-- Attribution de la fonction au role interne

ALTER FUNCTION dryft.verifier_eligibilite_client(
    BIGINT,
    BIGINT,
    TIMESTAMPTZ,
    TIMESTAMPTZ
)
OWNER TO dryft_eligibilite_owner;


-- Fonction du trigger

CREATE FUNCTION dryft.controler_eligibilite_reservation()
RETURNS TRIGGER
LANGUAGE plpgsql
SECURITY DEFINER
SET search_path = pg_catalog, pg_temp
AS $$
BEGIN

    IF NEW.statut IN (
        'EN_ATTENTE',
        'CONFIRMEE',
        'CONVERTIE'
    ) THEN

        PERFORM dryft.verifier_eligibilite_client(
            NEW.client_id,
            NEW.vehicule_id,
            NEW.date_debut,
            NEW.date_fin
        );

    END IF;

    RETURN NEW;

END;
$$;


ALTER FUNCTION dryft.controler_eligibilite_reservation()
OWNER TO dryft_eligibilite_owner;


REVOKE ALL ON FUNCTION
    dryft.controler_eligibilite_reservation()
FROM PUBLIC;


-- Activation du controle automatique

CREATE TRIGGER trg_verifier_eligibilite_reservation

BEFORE INSERT OR UPDATE OF
    client_id,
    vehicule_id,
    date_debut,
    date_fin,
    statut

ON dryft.reservations

FOR EACH ROW

EXECUTE FUNCTION
    dryft.controler_eligibilite_reservation();


COMMIT;