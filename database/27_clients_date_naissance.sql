BEGIN;

-- Droits limites au proprietaire du module client

GRANT SELECT (date_naissance),
      INSERT (date_naissance),
      UPDATE (date_naissance)
ON TABLE dryft.clients
TO dryft_client_owner;


-- Nouvelle fonction d'enregistrement

CREATE OR REPLACE FUNCTION dryft.enregistrer_client(
    p_jeton TEXT,
    p_id BIGINT,
    p_nom TEXT,
    p_prenom TEXT,
    p_cin TEXT,
    p_numero_permis TEXT,
    p_date_expiration DATE,
    p_telephone TEXT,
    p_email TEXT,
    p_adresse TEXT,
    p_date_naissance DATE
)
RETURNS BIGINT
LANGUAGE plpgsql
SECURITY DEFINER
SET search_path = pg_catalog, pg_temp
AS $$
DECLARE
    v_utilisateur BIGINT;
    v_id BIGINT;
    v_action TEXT;

BEGIN

    -- Verification des permissions

    v_utilisateur := dryft.exiger_permission(
        p_jeton,
        'CLIENTS_GESTION'
    );


    -- Verification des informations obligatoires

    IF COALESCE(btrim(p_nom), '') = ''
       OR COALESCE(btrim(p_prenom), '') = ''
       OR COALESCE(btrim(p_cin), '') = ''
       OR COALESCE(btrim(p_numero_permis), '') = ''
       OR COALESCE(btrim(p_telephone), '') = ''
       OR p_date_expiration IS NULL THEN

        RAISE EXCEPTION 'Informations client incompletes'
            USING ERRCODE = '23514';

    END IF;


    -- Verification de la date de naissance

    IF p_date_naissance IS NULL
       OR NOT isfinite(p_date_naissance)
       OR p_date_naissance > CURRENT_DATE THEN

        RAISE EXCEPTION 'Date de naissance invalide'
            USING ERRCODE = '23514';

    END IF;


    -- Verification du format de la date du permis

    IF NOT isfinite(p_date_expiration) THEN

        RAISE EXCEPTION 'Date expiration permis invalide'
            USING ERRCODE = '23514';

    END IF;


    -- Creation du client

    IF p_id IS NULL THEN

        INSERT INTO dryft.clients (
            nom,
            prenom,
            cin,
            numero_permis,
            date_expiration_permis,
            telephone,
            email,
            adresse,
            date_naissance
        )
        VALUES (
            btrim(p_nom),
            btrim(p_prenom),
            upper(btrim(p_cin)),
            upper(btrim(p_numero_permis)),
            p_date_expiration,
            btrim(p_telephone),
            NULLIF(lower(btrim(p_email)), ''),
            NULLIF(btrim(p_adresse), ''),
            p_date_naissance
        )
        RETURNING id INTO v_id;

        v_action := 'CLIENT_CREATION';

    ELSE

        -- Modification du client

        UPDATE dryft.clients
        SET
            nom = btrim(p_nom),
            prenom = btrim(p_prenom),
            cin = upper(btrim(p_cin)),
            numero_permis = upper(btrim(p_numero_permis)),
            date_expiration_permis = p_date_expiration,
            telephone = btrim(p_telephone),
            email = NULLIF(lower(btrim(p_email)), ''),
            adresse = NULLIF(btrim(p_adresse), ''),
            date_naissance = p_date_naissance

        WHERE id = p_id
          AND actif = TRUE

        RETURNING id INTO v_id;

        IF NOT FOUND THEN

            RAISE EXCEPTION
                'Client introuvable ou inactif';

        END IF;

        v_action := 'CLIENT_MODIFICATION';

    END IF;


    -- Journalisation

    INSERT INTO dryft.journal_audit (
        utilisateur_id,
        action,
        entite,
        entite_id
    )
    VALUES (
        v_utilisateur,
        v_action,
        'clients',
        v_id::TEXT
    );

    RETURN v_id;

END;
$$;


-- Remplacement de la fonction de consultation

DROP FUNCTION dryft.lister_clients(TEXT, BIGINT);

CREATE FUNCTION dryft.lister_clients(
    p_jeton TEXT,
    p_id BIGINT DEFAULT NULL
)
RETURNS TABLE (
    id BIGINT,
    nom TEXT,
    prenom TEXT,
    cin TEXT,
    numero_permis TEXT,
    date_expiration_permis DATE,
    telephone TEXT,
    email TEXT,
    adresse TEXT,
    actif BOOLEAN,
    date_naissance DATE
)
LANGUAGE plpgsql
SECURITY DEFINER
SET search_path = pg_catalog, pg_temp
AS $$
DECLARE
    v_utilisateur BIGINT;

BEGIN

    v_utilisateur := dryft.exiger_permission(
        p_jeton,
        'CLIENTS_LECTURE'
    );

    INSERT INTO dryft.journal_audit (
        utilisateur_id,
        action,
        entite,
        entite_id
    )
    VALUES (
        v_utilisateur,
        'CLIENTS_LECTURE',
        'clients',
        p_id::TEXT
    );

    RETURN QUERY

    SELECT
        c.id,
        c.nom::TEXT,
        c.prenom::TEXT,
        c.cin::TEXT,
        c.numero_permis::TEXT,
        c.date_expiration_permis,
        c.telephone::TEXT,
        c.email::TEXT,
        c.adresse::TEXT,
        c.actif,
        c.date_naissance

    FROM dryft.clients c

    WHERE p_id IS NULL OR c.id = p_id

    ORDER BY c.id;

END;
$$;


-- Conservation du proprietaire securise

ALTER FUNCTION dryft.enregistrer_client(
    TEXT, BIGINT, TEXT, TEXT, TEXT,
    TEXT, DATE, TEXT, TEXT, TEXT, DATE
)
OWNER TO dryft_client_owner;

ALTER FUNCTION dryft.lister_clients(
    TEXT, BIGINT
)
OWNER TO dryft_client_owner;


-- Protection des fonctions

REVOKE ALL ON FUNCTION dryft.enregistrer_client(
    TEXT, BIGINT, TEXT, TEXT, TEXT,
    TEXT, DATE, TEXT, TEXT, TEXT, DATE
)
FROM PUBLIC;

REVOKE ALL ON FUNCTION dryft.lister_clients(
    TEXT, BIGINT
)
FROM PUBLIC;


-- Autorisation de l'application

GRANT EXECUTE ON FUNCTION dryft.enregistrer_client(
    TEXT, BIGINT, TEXT, TEXT, TEXT,
    TEXT, DATE, TEXT, TEXT, TEXT, DATE
)
TO dryft_app;

GRANT EXECUTE ON FUNCTION dryft.lister_clients(
    TEXT, BIGINT
)
TO dryft_app;

COMMIT;