BEGIN;

-- Simulation du retrait de l'acces direct
REVOKE SELECT ON dryft.vehicules FROM dryft_app;

DO $$
DECLARE
    v_role_id INTEGER;

    v_email_a TEXT;
    v_email_b TEXT;
    v_password TEXT;

    v_jeton_a TEXT;
    v_jeton_b TEXT;

    v_agence_a INTEGER := 2;
    v_agence_b INTEGER := 3;

    v_vehicule_a BIGINT;
    v_vehicule_b BIGINT;

    v_total_a BIGINT;
    v_total_b BIGINT;

    v_refuse BOOLEAN;
BEGIN

    SELECT id INTO v_role_id
    FROM dryft.roles
    WHERE code = 'RESPONSABLE_AGENCE';

    -- Vehicules et resultats attendus

    SELECT MIN(id), COUNT(*)
    INTO v_vehicule_a, v_total_a
    FROM dryft.vehicules
    WHERE agence_id = v_agence_a;

    SELECT MIN(id), COUNT(*)
    INTO v_vehicule_b, v_total_b
    FROM dryft.vehicules
    WHERE agence_id = v_agence_b;

    IF v_vehicule_a IS NULL
       OR v_vehicule_b IS NULL THEN

        RAISE EXCEPTION
            'Deux agences avec vehicules sont necessaires';

    END IF;

    -- Comptes temporaires

    v_email_a := 'test.flotte.a.' ||
        txid_current() || '@dryft.local';

    v_email_b := 'test.flotte.b.' ||
        txid_current() || '@dryft.local';

    v_password := encode(
        dryft_crypto.gen_random_bytes(20),
        'hex'
    );

    INSERT INTO dryft.utilisateurs (
        nom, prenom, email,
        mot_de_passe_hash, role_id, agence_id
    )
    VALUES
    (
        'Test', 'Agence A', v_email_a,
        dryft_crypto.crypt(
            v_password,
            dryft_crypto.gen_salt('bf', 10)
        ),
        v_role_id, v_agence_a
    ),
    (
        'Test', 'Agence B', v_email_b,
        dryft_crypto.crypt(
            v_password,
            dryft_crypto.gen_salt('bf', 10)
        ),
        v_role_id, v_agence_b
    );

    -- Execution comme utilisateur applicatif

    SET LOCAL ROLE dryft_app;

    SELECT s.jeton INTO v_jeton_a
    FROM dryft.ouvrir_session(
        v_email_a, v_password
    ) s;

    SELECT s.jeton INTO v_jeton_b
    FROM dryft.ouvrir_session(
        v_email_b, v_password
    ) s;

    -- TEST 1

    IF (
        SELECT COUNT(*)
        FROM dryft.lister_vehicules(v_jeton_a)
    ) <> v_total_a
    OR EXISTS (
        SELECT 1
        FROM dryft.lister_vehicules(v_jeton_a) v
        WHERE v.agence_id <> v_agence_a
    ) THEN
        RAISE EXCEPTION 'TEST 1 FAILED';
    END IF;

    RAISE NOTICE '[PASS] Flotte agence A isolee';

    -- TEST 2

    IF (
        SELECT COUNT(*)
        FROM dryft.lister_vehicules(v_jeton_b)
    ) <> v_total_b
    OR EXISTS (
        SELECT 1
        FROM dryft.lister_vehicules(v_jeton_b) v
        WHERE v.agence_id <> v_agence_b
    ) THEN
        RAISE EXCEPTION 'TEST 2 FAILED';
    END IF;

    RAISE NOTICE '[PASS] Flotte agence B isolee';

    -- TEST 3

    IF NOT EXISTS (
        SELECT 1
        FROM dryft.lister_vehicules(
            v_jeton_a, FALSE, v_vehicule_a
        )
    ) THEN
        RAISE EXCEPTION 'TEST 3 FAILED';
    END IF;

    RAISE NOTICE '[PASS] Vehicule de son agence accessible';

    -- TEST 4

    IF EXISTS (
        SELECT 1
        FROM dryft.lister_vehicules(
            v_jeton_a, FALSE, v_vehicule_b
        )
    ) OR EXISTS (
        SELECT 1
        FROM dryft.lister_vehicules(
            v_jeton_b, FALSE, v_vehicule_a
        )
    ) THEN
        RAISE EXCEPTION 'TEST 4 FAILED';
    END IF;

    RAISE NOTICE '[PASS] Acces inter-agences refuse';

    -- TEST 5 : tentative de contournement SQL

    v_refuse := FALSE;

    BEGIN
        PERFORM 1 FROM dryft.vehicules LIMIT 1;
    EXCEPTION
        WHEN insufficient_privilege THEN
            v_refuse := TRUE;
    END;

    IF NOT v_refuse THEN
        RAISE EXCEPTION 'TEST 5 FAILED';
    END IF;

    IF has_any_column_privilege(
        'dryft_app',
        'dryft.vehicules',
        'SELECT'
    ) THEN
        RAISE EXCEPTION
            'Un droit de lecture residuel existe';
    END IF;

    RAISE NOTICE '[PASS] Acces SQL direct interdit';

    RESET ROLE;

    RAISE NOTICE 'SUCCESS: 5/5 TESTS PASSED';

END;
$$;

ROLLBACK;