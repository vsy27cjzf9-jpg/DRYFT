BEGIN;

CREATE OR REPLACE FUNCTION dryft.verifier_eligibilite_client(
    p_client_id BIGINT,
    p_vehicule_id BIGINT,
    p_date_debut TIMESTAMPTZ,
    p_date_fin TIMESTAMPTZ
)
RETURNS VOID
LANGUAGE plpgsql
SET search_path = pg_catalog, pg_temp
AS $$
DECLARE
    v_date_naissance DATE;
    v_expiration_permis DATE;
    v_actif BOOLEAN;

    v_date_depart DATE;
    v_date_retour DATE;

    v_age INTEGER;
    v_age_minimum INTEGER;
    v_categorie TEXT;

BEGIN

    -- Verification des dates

    IF p_date_debut IS NULL
       OR p_date_fin IS NULL
       OR NOT isfinite(p_date_debut)
       OR NOT isfinite(p_date_fin)
       OR p_date_fin <= p_date_debut THEN

        RAISE EXCEPTION
            'Dates de reservation invalides';

    END IF;

    -- Dates locales marocaines

    v_date_depart :=
        (p_date_debut AT TIME ZONE 'Africa/Casablanca')::DATE;

    v_date_retour :=
        (p_date_fin AT TIME ZONE 'Africa/Casablanca')::DATE;


    -- Recuperation du client

    SELECT
        c.date_naissance,
        c.date_expiration_permis,
        c.actif

    INTO
        v_date_naissance,
        v_expiration_permis,
        v_actif

    FROM dryft.clients c
    WHERE c.id = p_client_id;

    IF NOT FOUND THEN

        RAISE EXCEPTION 'Client introuvable';

    END IF;


    -- Verification du statut

    IF NOT v_actif THEN

        RAISE EXCEPTION 'Client desactive';

    END IF;


    -- Date de naissance obligatoire

    IF v_date_naissance IS NULL
       OR NOT isfinite(v_date_naissance) THEN

        RAISE EXCEPTION
            'Date de naissance manquante ou invalide';

    END IF;

    IF v_date_naissance > v_date_depart THEN

        RAISE EXCEPTION
            'Date de naissance invalide';

    END IF;


    -- Validite du permis jusqu'au retour prevu

    IF v_expiration_permis IS NULL
       OR NOT isfinite(v_expiration_permis)
       OR v_expiration_permis < v_date_retour THEN

        RAISE EXCEPTION
            'Permis de conduire expire ou invalide';

    END IF;


    -- Recuperation de la categorie du vehicule

    SELECT
        c.code,
        c.age_minimum

    INTO
        v_categorie,
        v_age_minimum

    FROM dryft.vehicules v

    JOIN dryft.categories_vehicules c
        ON c.id = v.categorie_id

    WHERE v.id = p_vehicule_id;

    IF NOT FOUND THEN

        RAISE EXCEPTION 'Vehicule introuvable';

    END IF;


    -- Calcul de l'age exact a la date de depart

    v_age := EXTRACT(
        YEAR FROM age(
            v_date_depart::TIMESTAMP,
            v_date_naissance::TIMESTAMP
        )
    )::INTEGER;


    -- Controle selon la categorie

    IF v_age < v_age_minimum THEN

        RAISE EXCEPTION
            'Age insuffisant pour la categorie % : % ans requis, % ans actuellement',
            v_categorie,
            v_age_minimum,
            v_age;

    END IF;

END;
$$;


-- Fonction interne, non accessible directement
-- par l'utilisateur applicatif

REVOKE ALL ON FUNCTION dryft.verifier_eligibilite_client(
    BIGINT,
    BIGINT,
    TIMESTAMPTZ,
    TIMESTAMPTZ
)
FROM PUBLIC;

COMMIT;