BEGIN;

-- Permission de consultation locale

INSERT INTO dryft.permissions (code, description)
VALUES (
    'AGENCE_VEHICULES_LECTURE',
    'Consulter les vehicules de son agence'
)
ON CONFLICT (code) DO NOTHING;

INSERT INTO dryft.role_permissions (
    role_id,
    permission_id
)
SELECT r.id, p.id
FROM dryft.roles r
CROSS JOIN dryft.permissions p
WHERE r.code = 'RESPONSABLE_AGENCE'
  AND p.code = 'AGENCE_VEHICULES_LECTURE'
ON CONFLICT DO NOTHING;


-- Fonction securisee de consultation

CREATE OR REPLACE FUNCTION dryft.lister_vehicules(
    p_jeton TEXT,
    p_disponibles BOOLEAN DEFAULT FALSE,
    p_id BIGINT DEFAULT NULL
)
RETURNS TABLE (
    id BIGINT,
    immatriculation TEXT,
    marque TEXT,
    modele TEXT,
    annee INTEGER,
    kilometrage INTEGER,
    agence_id INTEGER,
    statut TEXT,
    categorie TEXT,
    tarif_journalier BIGINT,
    forfait_km INTEGER,
    prix_km_supplementaire BIGINT
)
LANGUAGE plpgsql
SECURITY DEFINER
SET search_path = pg_catalog, pg_temp
AS $$
DECLARE
    v_utilisateur_id BIGINT;
    v_agence_id INTEGER;
    v_role TEXT;
BEGIN

    -- Verification initiale des permissions

    BEGIN
        v_utilisateur_id := dryft.exiger_permission(
            p_jeton,
            'VEHICULES_LECTURE'
        );

    EXCEPTION
        WHEN insufficient_privilege THEN

        v_utilisateur_id := dryft.exiger_permission(
            p_jeton,
            'AGENCE_VEHICULES_LECTURE'
        );
    END;

    -- Identification du role et de l'agence

    SELECT u.agence_id, r.code
    INTO v_agence_id, v_role
    FROM dryft.utilisateurs u
    JOIN dryft.roles r ON r.id = u.role_id
    WHERE u.id = v_utilisateur_id
      AND u.actif = TRUE;

    IF NOT FOUND THEN
        RAISE EXCEPTION 'Acces refuse'
            USING ERRCODE = '42501';
    END IF;

    -- Restrictions propres au responsable d'agence

    IF v_role = 'RESPONSABLE_AGENCE' THEN

        PERFORM dryft.exiger_permission(
            p_jeton,
            'AGENCE_VEHICULES_LECTURE'
        );

        IF v_agence_id IS NULL THEN
            RAISE EXCEPTION 'Agence non autorisee'
                USING ERRCODE = '42501';
        END IF;

    ELSE

        PERFORM dryft.exiger_permission(
            p_jeton,
            'VEHICULES_LECTURE'
        );

    END IF;

    -- Recuperation des vehicules autorises

    RETURN QUERY

    SELECT
        v.id::BIGINT,
        v.immatriculation::TEXT,
        v.marque::TEXT,
        v.modele::TEXT,
        v.annee::INTEGER,
        v.kilometrage::INTEGER,
        v.agence_id::INTEGER,
        v.statut::TEXT,
        c.code::TEXT,
        c.tarif_journalier::BIGINT,
        c.forfait_km::INTEGER,
        c.prix_km_supplementaire::BIGINT

    FROM dryft.vehicules v

    JOIN dryft.categories_vehicules c
        ON c.id = v.categorie_id

    WHERE
        (
            v_role <> 'RESPONSABLE_AGENCE'
            OR v.agence_id = v_agence_id
        )
        AND (
            p_disponibles IS NOT TRUE
            OR v.statut = 'DISPONIBLE'
        )
        AND (
            p_id IS NULL
            OR v.id = p_id
        )

    ORDER BY v.id;

END;
$$;


-- Securisation des droits d'execution

REVOKE ALL ON FUNCTION
    dryft.lister_vehicules(TEXT, BOOLEAN, BIGINT)
FROM PUBLIC;

GRANT EXECUTE ON FUNCTION
    dryft.lister_vehicules(TEXT, BOOLEAN, BIGINT)
TO dryft_app;

COMMIT;