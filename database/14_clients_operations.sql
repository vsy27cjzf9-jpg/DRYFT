BEGIN;

CREATE ROLE dryft_client_owner
NOLOGIN
NOSUPERUSER
NOCREATEDB
NOCREATEROLE
NOREPLICATION
NOBYPASSRLS;

GRANT USAGE ON SCHEMA dryft
TO dryft_client_owner;

GRANT SELECT, INSERT, UPDATE
ON dryft.clients
TO dryft_client_owner;

GRANT USAGE ON SEQUENCE dryft.clients_id_seq
TO dryft_client_owner;

GRANT INSERT ON dryft.journal_audit
TO dryft_client_owner;

GRANT USAGE ON SEQUENCE dryft.journal_audit_id_seq
TO dryft_client_owner;

GRANT EXECUTE ON FUNCTION
    dryft.exiger_permission(TEXT, TEXT)
TO dryft_client_owner;

REVOKE ALL ON dryft.clients
FROM PUBLIC, dryft_app;


-- READ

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
    actif BOOLEAN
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
        utilisateur_id, action, entite, entite_id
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
        c.actif

    FROM dryft.clients c

    WHERE p_id IS NULL OR c.id = p_id

    ORDER BY c.id;

END;
$$;


-- CREATE and UPDATE

CREATE FUNCTION dryft.enregistrer_client(
    p_jeton TEXT,
    p_id BIGINT,
    p_nom TEXT,
    p_prenom TEXT,
    p_cin TEXT,
    p_numero_permis TEXT,
    p_date_expiration DATE,
    p_telephone TEXT,
    p_email TEXT,
    p_adresse TEXT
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

    v_utilisateur := dryft.exiger_permission(
        p_jeton,
        'CLIENTS_GESTION'
    );

    IF COALESCE(btrim(p_nom), '') = ''
       OR COALESCE(btrim(p_prenom), '') = ''
       OR COALESCE(btrim(p_cin), '') = ''
       OR COALESCE(btrim(p_numero_permis), '') = ''
       OR COALESCE(btrim(p_telephone), '') = ''
       OR p_date_expiration IS NULL THEN

        RAISE EXCEPTION 'Informations client incompletes'
            USING ERRCODE = '23514';

    END IF;

    IF p_id IS NULL THEN

        INSERT INTO dryft.clients (
            nom,
            prenom,
            cin,
            numero_permis,
            date_expiration_permis,
            telephone,
            email,
            adresse
        )
        VALUES (
            btrim(p_nom),
            btrim(p_prenom),
            upper(btrim(p_cin)),
            upper(btrim(p_numero_permis)),
            p_date_expiration,
            btrim(p_telephone),
            NULLIF(lower(btrim(p_email)), ''),
            NULLIF(btrim(p_adresse), '')
        )
        RETURNING id INTO v_id;

        v_action := 'CLIENT_CREATION';

    ELSE

        UPDATE dryft.clients
        SET
            nom = btrim(p_nom),
            prenom = btrim(p_prenom),
            cin = upper(btrim(p_cin)),
            numero_permis = upper(btrim(p_numero_permis)),
            date_expiration_permis = p_date_expiration,
            telephone = btrim(p_telephone),
            email = NULLIF(lower(btrim(p_email)), ''),
            adresse = NULLIF(btrim(p_adresse), '')

        WHERE id = p_id
          AND actif = TRUE

        RETURNING id INTO v_id;

        IF NOT FOUND THEN

            RAISE EXCEPTION 'Client introuvable ou inactif';

        END IF;

        v_action := 'CLIENT_MODIFICATION';

    END IF;

    INSERT INTO dryft.journal_audit (
        utilisateur_id, action, entite, entite_id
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


-- SOFT DELETE

CREATE FUNCTION dryft.desactiver_client(
    p_jeton TEXT,
    p_id BIGINT
)
RETURNS VOID
LANGUAGE plpgsql
SECURITY DEFINER
SET search_path = pg_catalog, pg_temp
AS $$
DECLARE
    v_utilisateur BIGINT;
BEGIN

    v_utilisateur := dryft.exiger_permission(
        p_jeton,
        'CLIENTS_GESTION'
    );

    UPDATE dryft.clients
    SET actif = FALSE
    WHERE id = p_id
      AND actif = TRUE;

    IF NOT FOUND THEN

        RAISE EXCEPTION 'Client introuvable ou inactif';

    END IF;

    INSERT INTO dryft.journal_audit (
        utilisateur_id, action, entite, entite_id
    )
    VALUES (
        v_utilisateur,
        'CLIENT_DESACTIVATION',
        'clients',
        p_id::TEXT
    );

END;
$$;


-- Function access protection

REVOKE ALL ON FUNCTION
    dryft.lister_clients(TEXT, BIGINT)
FROM PUBLIC;

REVOKE ALL ON FUNCTION
    dryft.enregistrer_client(
        TEXT, BIGINT, TEXT, TEXT, TEXT,
        TEXT, DATE, TEXT, TEXT, TEXT
    )
FROM PUBLIC;

REVOKE ALL ON FUNCTION
    dryft.desactiver_client(TEXT, BIGINT)
FROM PUBLIC;


GRANT CREATE ON SCHEMA dryft
TO dryft_client_owner;

ALTER FUNCTION
    dryft.lister_clients(TEXT, BIGINT)
OWNER TO dryft_client_owner;

ALTER FUNCTION
    dryft.enregistrer_client(
        TEXT, BIGINT, TEXT, TEXT, TEXT,
        TEXT, DATE, TEXT, TEXT, TEXT
    )
OWNER TO dryft_client_owner;

ALTER FUNCTION
    dryft.desactiver_client(TEXT, BIGINT)
OWNER TO dryft_client_owner;

REVOKE CREATE ON SCHEMA dryft
FROM dryft_client_owner;


GRANT EXECUTE ON FUNCTION
    dryft.lister_clients(TEXT, BIGINT)
TO dryft_app;

GRANT EXECUTE ON FUNCTION
    dryft.enregistrer_client(
        TEXT, BIGINT, TEXT, TEXT, TEXT,
        TEXT, DATE, TEXT, TEXT, TEXT
    )
TO dryft_app;

GRANT EXECUTE ON FUNCTION
    dryft.desactiver_client(TEXT, BIGINT)
TO dryft_app;


-- Require session-based login for the application

REVOKE EXECUTE ON FUNCTION
    dryft.authentifier(TEXT, TEXT)
FROM dryft_app;

COMMIT;