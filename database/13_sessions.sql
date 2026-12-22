BEGIN;

CREATE TABLE dryft.sessions_auth (
    token_hash BYTEA PRIMARY KEY
        CHECK (octet_length(token_hash) = 32),

    utilisateur_id BIGINT NOT NULL
        REFERENCES dryft.utilisateurs(id)
        ON DELETE CASCADE,

    date_creation TIMESTAMPTZ NOT NULL
        DEFAULT CURRENT_TIMESTAMP,

    date_expiration TIMESTAMPTZ NOT NULL
        DEFAULT (CURRENT_TIMESTAMP + INTERVAL '8 hours'),

    date_revocation TIMESTAMPTZ
);

CREATE INDEX idx_sessions_utilisateur
    ON dryft.sessions_auth(utilisateur_id);

REVOKE ALL ON dryft.sessions_auth
FROM PUBLIC, dryft_app;

GRANT SELECT, INSERT, UPDATE
ON dryft.sessions_auth
TO dryft_auth_owner;

GRANT SELECT ON dryft.role_permissions,
    dryft.permissions
TO dryft_auth_owner;


-- Open an authenticated session

CREATE FUNCTION dryft.ouvrir_session(
    p_email TEXT,
    p_mot_de_passe TEXT
)
RETURNS TABLE (
    utilisateur_id BIGINT,
    nom TEXT,
    prenom TEXT,
    email TEXT,
    role_id INT,
    role_code TEXT,
    jeton TEXT
)
LANGUAGE plpgsql
SECURITY DEFINER
SET search_path = pg_catalog, pg_temp
AS $$
DECLARE
    compte RECORD;
    v_jeton TEXT;
BEGIN

    SELECT * INTO compte
    FROM dryft.authentifier(
        p_email, p_mot_de_passe
    );

    IF NOT FOUND THEN
        RETURN;
    END IF;

    v_jeton := encode(
        dryft_crypto.gen_random_bytes(32),
        'hex'
    );

    INSERT INTO dryft.sessions_auth (
        token_hash,
        utilisateur_id
    )
    VALUES (
        dryft_crypto.digest(v_jeton, 'sha256'),
        compte.utilisateur_id
    );

    RETURN QUERY
    SELECT
        compte.utilisateur_id,
        compte.nom,
        compte.prenom,
        compte.email,
        compte.role_id,
        compte.role_code,
        v_jeton;

END;
$$;


-- Verify the authenticated user's permissions

CREATE FUNCTION dryft.exiger_permission(
    p_jeton TEXT,
    p_permission TEXT
)
RETURNS BIGINT
LANGUAGE plpgsql
SECURITY DEFINER
SET search_path = pg_catalog, pg_temp
AS $$
DECLARE
    v_utilisateur_id BIGINT;
BEGIN

    IF p_jeton IS NULL
       OR p_jeton !~ '^[0-9a-f]{64}$' THEN

        RAISE EXCEPTION 'Acces refuse'
            USING ERRCODE = '42501';

    END IF;

    SELECT s.utilisateur_id
    INTO v_utilisateur_id

    FROM dryft.sessions_auth s

    JOIN dryft.utilisateurs u
        ON u.id = s.utilisateur_id

    JOIN dryft.role_permissions rp
        ON rp.role_id = u.role_id

    JOIN dryft.permissions p
        ON p.id = rp.permission_id

    WHERE s.token_hash =
        dryft_crypto.digest(p_jeton, 'sha256')

      AND s.date_expiration > clock_timestamp()
      AND s.date_revocation IS NULL
      AND u.actif = TRUE
      AND p.code = p_permission;

    IF NOT FOUND THEN

        RAISE EXCEPTION 'Acces refuse'
            USING ERRCODE = '42501';

    END IF;

    RETURN v_utilisateur_id;

END;
$$;


-- Logout and revoke the session

CREATE FUNCTION dryft.fermer_session(
    p_jeton TEXT
)
RETURNS VOID
LANGUAGE plpgsql
SECURITY DEFINER
SET search_path = pg_catalog, pg_temp
AS $$
BEGIN

    UPDATE dryft.sessions_auth
    SET date_revocation = clock_timestamp()

    WHERE token_hash =
        dryft_crypto.digest(p_jeton, 'sha256')

      AND date_revocation IS NULL;

END;
$$;


-- Restrict function privileges

REVOKE ALL ON FUNCTION
    dryft.ouvrir_session(TEXT, TEXT)
FROM PUBLIC;

REVOKE ALL ON FUNCTION
    dryft.exiger_permission(TEXT, TEXT)
FROM PUBLIC;

REVOKE ALL ON FUNCTION
    dryft.fermer_session(TEXT)
FROM PUBLIC;


GRANT CREATE ON SCHEMA dryft
TO dryft_auth_owner;

ALTER FUNCTION
    dryft.ouvrir_session(TEXT, TEXT)
OWNER TO dryft_auth_owner;

ALTER FUNCTION
    dryft.exiger_permission(TEXT, TEXT)
OWNER TO dryft_auth_owner;

ALTER FUNCTION
    dryft.fermer_session(TEXT)
OWNER TO dryft_auth_owner;

REVOKE CREATE ON SCHEMA dryft
FROM dryft_auth_owner;


GRANT EXECUTE ON FUNCTION
    dryft.ouvrir_session(TEXT, TEXT)
TO dryft_app;

GRANT EXECUTE ON FUNCTION
    dryft.exiger_permission(TEXT, TEXT)
TO dryft_app;

GRANT EXECUTE ON FUNCTION
    dryft.fermer_session(TEXT)
TO dryft_app;

COMMIT;