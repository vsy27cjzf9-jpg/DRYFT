BEGIN;

-- Proprietaire technique sans acces direct de connexion

CREATE ROLE dryft_flotte_owner NOLOGIN;

GRANT USAGE, CREATE ON SCHEMA dryft
TO dryft_flotte_owner;

GRANT SELECT, INSERT, UPDATE
ON dryft.vehicules
TO dryft_flotte_owner;

GRANT SELECT ON
    dryft.agences,
    dryft.categories_vehicules,
    dryft.reservations,
    dryft.locations,
    dryft.maintenances
TO dryft_flotte_owner;

GRANT INSERT ON dryft.journal_audit
TO dryft_flotte_owner;

GRANT EXECUTE ON FUNCTION
    dryft.exiger_permission(TEXT, TEXT)
TO dryft_flotte_owner;


-- Autorisations sur les sequences necessaires

DO $$
DECLARE
    v_table TEXT;
    v_sequence TEXT;
BEGIN
    FOREACH v_table IN ARRAY ARRAY[
        'dryft.vehicules',
        'dryft.journal_audit'
    ]
    LOOP
        v_sequence := pg_get_serial_sequence(
            v_table, 'id'
        );

        IF v_sequence IS NOT NULL THEN
            EXECUTE format(
                'GRANT USAGE ON SEQUENCE %s TO dryft_flotte_owner',
                v_sequence
            );
        END IF;
    END LOOP;
END;
$$;


-- Verification des engagements du vehicule

CREATE FUNCTION dryft.flotte_vehicule_engage(
    p_id BIGINT
)
RETURNS BOOLEAN
LANGUAGE sql
STABLE
SET search_path TO pg_catalog, pg_temp
AS $$
    SELECT

        EXISTS (
            SELECT 1
            FROM dryft.reservations r
            WHERE r.vehicule_id = p_id
              AND r.statut IN (
                  'EN_ATTENTE',
                  'CONFIRMEE'
              )
        )

        OR EXISTS (
            SELECT 1
            FROM dryft.locations l
            WHERE l.vehicule_id = p_id
              AND l.date_retour_reelle IS NULL
        )

        OR EXISTS (
            SELECT 1
            FROM dryft.maintenances m
            WHERE m.vehicule_id = p_id
              AND m.statut IN (
                  'PLANIFIEE',
                  'EN_COURS'
              )
        );
$$;


-- CREATION ET MODIFICATION

CREATE FUNCTION dryft.enregistrer_vehicule(
    p_jeton TEXT,
    p_id BIGINT,
    p_immatriculation TEXT,
    p_marque TEXT,
    p_modele TEXT,
    p_annee INTEGER,
    p_kilometrage INTEGER,
    p_agence_id INTEGER,
    p_categorie TEXT
)
RETURNS BIGINT
LANGUAGE plpgsql
SECURITY DEFINER
SET search_path TO pg_catalog, pg_temp
AS $$
DECLARE

    v_utilisateur BIGINT;
    v_id BIGINT;
    v_categorie INTEGER;
    v_ancien dryft.vehicules%ROWTYPE;
    v_action TEXT;

BEGIN

    -- Verification de la permission

    v_utilisateur := dryft.exiger_permission(
        p_jeton,
        'VEHICULES_GESTION'
    );

    IF v_utilisateur IS NULL THEN
        RAISE EXCEPTION 'Acces refuse'
            USING ERRCODE = '42501';
    END IF;


    -- Validation des champs

    IF COALESCE(btrim(p_immatriculation), '') = ''
       OR COALESCE(btrim(p_marque), '') = ''
       OR COALESCE(btrim(p_modele), '') = ''
       OR length(btrim(p_immatriculation)) > 30
       OR length(btrim(p_marque)) > 80
       OR length(btrim(p_modele)) > 80
    THEN
        RAISE EXCEPTION
            'Informations vehicule invalides';
    END IF;


    IF p_annee IS NULL
       OR p_annee < 1886
       OR p_annee > EXTRACT(YEAR FROM CURRENT_DATE) + 1
    THEN
        RAISE EXCEPTION 'Annee invalide';
    END IF;


    IF p_kilometrage IS NULL
       OR p_kilometrage < 0
    THEN
        RAISE EXCEPTION 'Kilometrage invalide';
    END IF;


    -- Verification de l'agence

    IF NOT EXISTS (
        SELECT 1
        FROM dryft.agences
        WHERE id = p_agence_id
          AND actif = TRUE
    ) THEN

        RAISE EXCEPTION
            'Agence introuvable ou inactive';

    END IF;


    -- Recherche de la categorie

    SELECT id
    INTO v_categorie

    FROM dryft.categories_vehicules

    WHERE code = upper(btrim(p_categorie));

    IF NOT FOUND THEN

        RAISE EXCEPTION
            'Categorie introuvable';

    END IF;


    -- Creation

    IF p_id IS NULL THEN

        INSERT INTO dryft.vehicules (
            immatriculation,
            marque,
            modele,
            annee,
            kilometrage,
            statut,
            agence_id,
            categorie_id
        )
        VALUES (
            upper(btrim(p_immatriculation)),
            btrim(p_marque),
            btrim(p_modele),
            p_annee::SMALLINT,
            p_kilometrage,
            'DISPONIBLE',
            p_agence_id,
            v_categorie
        )

        RETURNING id INTO v_id;

        v_action := 'VEHICULE_CREATION';


    -- Modification

    ELSE

        SELECT *
        INTO v_ancien

        FROM dryft.vehicules

        WHERE id = p_id

        FOR UPDATE;

        IF NOT FOUND THEN

            RAISE EXCEPTION
                'Vehicule introuvable';

        END IF;


        IF v_ancien.statut NOT IN (
            'DISPONIBLE',
            'HORS_SERVICE'
        ) THEN

            RAISE EXCEPTION
                'Vehicule non modifiable dans son etat actuel';

        END IF;


        IF p_kilometrage < v_ancien.kilometrage THEN

            RAISE EXCEPTION
                'Le kilometrage ne peut pas diminuer';

        END IF;


        IF (
            p_agence_id <> v_ancien.agence_id
            OR v_categorie <> v_ancien.categorie_id
        )
        AND dryft.flotte_vehicule_engage(p_id)
        THEN

            RAISE EXCEPTION
                'Changement impossible : vehicule engage';

        END IF;


        UPDATE dryft.vehicules
        SET
            immatriculation =
                upper(btrim(p_immatriculation)),

            marque = btrim(p_marque),

            modele = btrim(p_modele),

            annee = p_annee::SMALLINT,

            kilometrage = p_kilometrage,

            agence_id = p_agence_id,

            categorie_id = v_categorie

        WHERE id = p_id

        RETURNING id INTO v_id;

        v_action := 'VEHICULE_MODIFICATION';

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
        'vehicules',
        v_id::TEXT
    );

    RETURN v_id;

END;
$$;


-- MISE HORS SERVICE

CREATE FUNCTION dryft.mettre_vehicule_hors_service(
    p_jeton TEXT,
    p_id BIGINT
)
RETURNS VOID
LANGUAGE plpgsql
SECURITY DEFINER
SET search_path TO pg_catalog, pg_temp
AS $$
DECLARE

    v_utilisateur BIGINT;
    v_statut TEXT;

BEGIN

    v_utilisateur := dryft.exiger_permission(
        p_jeton,
        'VEHICULES_GESTION'
    );

    IF v_utilisateur IS NULL THEN

        RAISE EXCEPTION 'Acces refuse'
            USING ERRCODE = '42501';

    END IF;


    SELECT statut
    INTO v_statut

    FROM dryft.vehicules

    WHERE id = p_id

    FOR UPDATE;


    IF NOT FOUND THEN

        RAISE EXCEPTION
            'Vehicule introuvable';

    END IF;


    IF v_statut = 'HORS_SERVICE' THEN
        RETURN;
    END IF;


    IF v_statut <> 'DISPONIBLE'
       OR dryft.flotte_vehicule_engage(p_id)
    THEN

        RAISE EXCEPTION
            'Vehicule engage : mise hors service impossible';

    END IF;


    UPDATE dryft.vehicules

    SET statut = 'HORS_SERVICE'

    WHERE id = p_id;


    INSERT INTO dryft.journal_audit (
        utilisateur_id,
        action,
        entite,
        entite_id
    )
    VALUES (
        v_utilisateur,
        'VEHICULE_HORS_SERVICE',
        'vehicules',
        p_id::TEXT
    );

END;
$$;


-- Attribution des proprietaires

ALTER FUNCTION dryft.flotte_vehicule_engage(
    BIGINT
)
OWNER TO dryft_flotte_owner;

ALTER FUNCTION dryft.enregistrer_vehicule(
    TEXT, BIGINT, TEXT, TEXT, TEXT,
    INTEGER, INTEGER, INTEGER, TEXT
)
OWNER TO dryft_flotte_owner;

ALTER FUNCTION dryft.mettre_vehicule_hors_service(
    TEXT, BIGINT
)
OWNER TO dryft_flotte_owner;


-- Securisation

REVOKE ALL ON FUNCTION
    dryft.flotte_vehicule_engage(BIGINT)
FROM PUBLIC;

REVOKE ALL ON FUNCTION
    dryft.enregistrer_vehicule(
        TEXT, BIGINT, TEXT, TEXT, TEXT,
        INTEGER, INTEGER, INTEGER, TEXT
    )
FROM PUBLIC;

REVOKE ALL ON FUNCTION
    dryft.mettre_vehicule_hors_service(
        TEXT, BIGINT
    )
FROM PUBLIC;


GRANT EXECUTE ON FUNCTION
    dryft.enregistrer_vehicule(
        TEXT, BIGINT, TEXT, TEXT, TEXT,
        INTEGER, INTEGER, INTEGER, TEXT
    )
TO dryft_app;

GRANT EXECUTE ON FUNCTION
    dryft.mettre_vehicule_hors_service(
        TEXT, BIGINT
    )
TO dryft_app;

REVOKE CREATE ON SCHEMA dryft
FROM dryft_flotte_owner;

COMMIT;