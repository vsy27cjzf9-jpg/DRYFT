BEGIN;

CREATE SCHEMA IF NOT EXISTS dryft_crypto
AUTHORIZATION postgres;

REVOKE ALL ON SCHEMA dryft_crypto FROM PUBLIC;

CREATE EXTENSION IF NOT EXISTS pgcrypto
WITH SCHEMA dryft_crypto;


-- Create a dedicated authentication role

CREATE ROLE dryft_auth_owner
NOLOGIN
NOSUPERUSER
NOCREATEDB
NOCREATEROLE
NOREPLICATION
NOBYPASSRLS;

GRANT USAGE ON SCHEMA dryft, dryft_crypto
TO dryft_auth_owner;

GRANT SELECT ON dryft.utilisateurs, dryft.roles
TO dryft_auth_owner;

GRANT INSERT ON dryft.journal_audit
TO dryft_auth_owner;

GRANT USAGE ON SEQUENCE dryft.journal_audit_id_seq
TO dryft_auth_owner;


-- Private account creation function

CREATE FUNCTION dryft.creer_utilisateur(
    p_nom TEXT,
    p_prenom TEXT,
    p_email TEXT,
    p_mot_de_passe TEXT,
    p_role TEXT
)
RETURNS BIGINT
LANGUAGE plpgsql
SET search_path = pg_catalog, pg_temp
AS $$
DECLARE
    v_role_id INT;
    v_utilisateur_id BIGINT;
BEGIN

    IF p_mot_de_passe IS NULL
       OR char_length(p_mot_de_passe) < 12
       OR octet_length(p_mot_de_passe) > 72 THEN

        RAISE EXCEPTION
            'Le mot de passe doit contenir au moins 12 caracteres et au maximum 72 octets';

    END IF;

    SELECT id INTO v_role_id
    FROM dryft.roles
    WHERE code = p_role;

    IF NOT FOUND THEN
        RAISE EXCEPTION 'Role inexistant';
    END IF;

    INSERT INTO dryft.utilisateurs (
        nom,
        prenom,
        email,
        mot_de_passe_hash,
        role_id
    )
    VALUES (
        p_nom,
        p_prenom,
        lower(btrim(p_email)),
        dryft_crypto.crypt(
            p_mot_de_passe,
            dryft_crypto.gen_salt('bf', 12)
        ),
        v_role_id
    )
    RETURNING id INTO v_utilisateur_id;

    RETURN v_utilisateur_id;

END;
$$;

REVOKE ALL ON FUNCTION dryft.creer_utilisateur(
    TEXT, TEXT, TEXT, TEXT, TEXT
) FROM PUBLIC, dryft_app;


-- Authentication function

CREATE FUNCTION dryft.authentifier(
    p_email TEXT,
    p_mot_de_passe TEXT
)
RETURNS TABLE (
    utilisateur_id BIGINT,
    nom TEXT,
    prenom TEXT,
    email TEXT,
    role_id INT,
    role_code TEXT
)
LANGUAGE plpgsql
SECURITY DEFINER
SET search_path = pg_catalog, pg_temp
AS $$
DECLARE
    compte RECORD;
    v_hash TEXT;
BEGIN

    IF p_email IS NULL
       OR p_mot_de_passe IS NULL
       OR octet_length(p_mot_de_passe)
          NOT BETWEEN 1 AND 72 THEN

        RETURN;

    END IF;

    SELECT
        u.id,
        u.nom::TEXT AS nom,
        u.prenom::TEXT AS prenom,
        u.email::TEXT AS email,
        u.mot_de_passe_hash,
        u.actif,
        r.id AS role_id,
        r.code::TEXT AS role_code

    INTO compte

    FROM dryft.utilisateurs u
    JOIN dryft.roles r ON r.id = u.role_id

    WHERE lower(u.email) = lower(btrim(p_email));

    IF NOT FOUND THEN

        PERFORM dryft_crypto.crypt(
            p_mot_de_passe,
            dryft_crypto.gen_salt('bf', 12)
        );

        INSERT INTO dryft.journal_audit (
            action, entite, resultat
        )
        VALUES (
            'LOGIN', 'utilisateurs', 'ECHEC'
        );

        RETURN;

    END IF;

    v_hash := dryft_crypto.crypt(
        p_mot_de_passe,
        compte.mot_de_passe_hash
    );

    IF v_hash IS DISTINCT FROM compte.mot_de_passe_hash
       OR NOT compte.actif THEN

        INSERT INTO dryft.journal_audit (
            utilisateur_id, action, entite, resultat
        )
        VALUES (
            compte.id, 'LOGIN', 'utilisateurs', 'ECHEC'
        );

        RETURN;

    END IF;

    INSERT INTO dryft.journal_audit (
        utilisateur_id, action, entite, resultat
    )
    VALUES (
        compte.id, 'LOGIN', 'utilisateurs', 'SUCCES'
    );

    RETURN QUERY

    SELECT
        compte.id,
        compte.nom,
        compte.prenom,
        compte.email,
        compte.role_id,
        compte.role_code;

END;
$$;

REVOKE ALL ON FUNCTION dryft.authentifier(TEXT, TEXT)
FROM PUBLIC;

GRANT CREATE ON SCHEMA dryft TO dryft_auth_owner;

ALTER FUNCTION dryft.authentifier(TEXT, TEXT)
OWNER TO dryft_auth_owner;

REVOKE CREATE ON SCHEMA dryft FROM dryft_auth_owner;

GRANT EXECUTE ON FUNCTION dryft.authentifier(TEXT, TEXT)
TO dryft_app;

COMMIT;