BEGIN;

INSERT INTO dryft.permissions (code, description)
VALUES (
    'AGENCE_TABLEAU_BORD',
    'Consulter le tableau de bord de son agence'
)
ON CONFLICT (code) DO NOTHING;

INSERT INTO dryft.role_permissions (role_id, permission_id)
SELECT r.id, p.id
FROM dryft.roles r
CROSS JOIN dryft.permissions p
WHERE r.code = 'RESPONSABLE_AGENCE'
  AND p.code = 'AGENCE_TABLEAU_BORD'
ON CONFLICT DO NOTHING;


CREATE FUNCTION dryft.tableau_bord_agence(p_jeton TEXT)
RETURNS TABLE (
    id_agence INTEGER,
    total_vehicules BIGINT,
    vehicules_disponibles BIGINT,
    reservations_confirmees BIGINT,
    locations_actives BIGINT,
    montant_facture_centimes NUMERIC,
    montant_encaisse_centimes NUMERIC
)
LANGUAGE plpgsql
SECURITY DEFINER
SET search_path = pg_catalog, pg_temp
AS $$
DECLARE
    v_utilisateur_id BIGINT;
    v_agence_id INTEGER;
BEGIN

    -- Verification de la session et de la permission
    v_utilisateur_id := dryft.exiger_permission(
        p_jeton,
        'AGENCE_TABLEAU_BORD'
    );

    -- Identification automatique de l'agence
    SELECT u.agence_id
    INTO v_agence_id
    FROM dryft.utilisateurs u
    JOIN dryft.roles r ON r.id = u.role_id
    WHERE u.id = v_utilisateur_id
      AND u.actif = TRUE
      AND r.code = 'RESPONSABLE_AGENCE';

    IF v_agence_id IS NULL THEN
        RAISE EXCEPTION 'Acces refuse : agence non autorisee'
            USING ERRCODE = '42501';
    END IF;

    RETURN QUERY
    SELECT
        v_agence_id,

        (SELECT COUNT(*)
         FROM dryft.vehicules v
         WHERE v.agence_id = v_agence_id),

        (SELECT COUNT(*)
         FROM dryft.vehicules v
         WHERE v.agence_id = v_agence_id
           AND v.statut = 'DISPONIBLE'),

        (SELECT COUNT(*)
         FROM dryft.reservations r
         WHERE r.agence_depart_id = v_agence_id
           AND r.statut = 'CONFIRMEE'),

        (SELECT COUNT(*)
         FROM dryft.locations l
         JOIN dryft.reservations r
             ON r.id = l.reservation_id
         WHERE r.agence_depart_id = v_agence_id
           AND l.statut = 'ACTIVE'),

        (SELECT COALESCE(SUM(f.montant_total::NUMERIC), 0)
         FROM dryft.factures f
         JOIN dryft.locations l ON l.id = f.location_id
         JOIN dryft.reservations r ON r.id = l.reservation_id
         WHERE r.agence_depart_id = v_agence_id),

        (SELECT COALESCE(SUM(f.montant_encaisse::NUMERIC), 0)
         FROM dryft.factures f
         JOIN dryft.locations l ON l.id = f.location_id
         JOIN dryft.reservations r ON r.id = l.reservation_id
         WHERE r.agence_depart_id = v_agence_id);

END;
$$;

-- Restriction des droits d'execution
REVOKE ALL ON FUNCTION
dryft.tableau_bord_agence(TEXT) FROM PUBLIC;

GRANT EXECUTE ON FUNCTION
dryft.tableau_bord_agence(TEXT) TO dryft_app;

COMMIT;