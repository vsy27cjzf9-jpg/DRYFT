BEGIN;

DO $$
DECLARE
    v_agence_a INTEGER := 2;
    v_agence_b INTEGER := 3;

    v_role_id INTEGER;
    v_technicien_id INTEGER;

    v_email_a TEXT;
    v_email_b TEXT;
    v_email_tech TEXT;

    v_password TEXT;
    v_jeton_a TEXT;
    v_jeton_b TEXT;
    v_jeton_tech TEXT;

    v_total_a BIGINT;
    v_total_b BIGINT;

    v_result RECORD;
    v_refuse BOOLEAN;
BEGIN

    SELECT id INTO v_role_id
    FROM dryft.roles
    WHERE code = 'RESPONSABLE_AGENCE';

    SELECT id INTO v_technicien_id
    FROM dryft.roles
    WHERE code = 'TECHNICIEN';

    v_password := encode(
        dryft_crypto.gen_random_bytes(20),
        'hex'
    );

    v_email_a := 'test.agence.a.' || txid_current()
        || '@dryft.local';

    v_email_b := 'test.agence.b.' || txid_current()
        || '@dryft.local';

    v_email_tech := 'test.tech.' || txid_current()
        || '@dryft.local';

    -- Creation des comptes temporaires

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
    ),
    (
        'Test', 'Technicien', v_email_tech,
        dryft_crypto.crypt(
            v_password,
            dryft_crypto.gen_salt('bf', 10)
        ),
        v_technicien_id, NULL
    );

    -- Resultats attendus

    SELECT COUNT(*) INTO v_total_a
    FROM dryft.vehicules
    WHERE agence_id = v_agence_a;

    SELECT COUNT(*) INTO v_total_b
    FROM dryft.vehicules
    WHERE agence_id = v_agence_b;

    -- Execution avec les droits de l'application

    SET LOCAL ROLE dryft_app;

    SELECT s.jeton INTO v_jeton_a
    FROM dryft.ouvrir_session(v_email_a, v_password) s;

    SELECT s.jeton INTO v_jeton_b
    FROM dryft.ouvrir_session(v_email_b, v_password) s;

    SELECT s.jeton INTO v_jeton_tech
    FROM dryft.ouvrir_session(v_email_tech, v_password) s;

    -- TEST 1 : Authentification

    IF v_jeton_a IS NULL
       OR v_jeton_b IS NULL
       OR v_jeton_tech IS NULL THEN
        RAISE EXCEPTION 'TEST 1 FAILED';
    END IF;

    RAISE NOTICE '[PASS] Authentification';

    -- TEST 2 : Responsable agence A

    SELECT * INTO v_result
    FROM dryft.tableau_bord_agence(v_jeton_a);

    IF v_result.id_agence IS DISTINCT FROM v_agence_a
       OR v_result.total_vehicules IS DISTINCT FROM v_total_a THEN
        RAISE EXCEPTION 'TEST 2 FAILED';
    END IF;

    RAISE NOTICE '[PASS] Isolation agence A';

    -- TEST 3 : Responsable agence B

    SELECT * INTO v_result
    FROM dryft.tableau_bord_agence(v_jeton_b);

    IF v_result.id_agence IS DISTINCT FROM v_agence_b
       OR v_result.total_vehicules IS DISTINCT FROM v_total_b THEN
        RAISE EXCEPTION 'TEST 3 FAILED';
    END IF;

    RAISE NOTICE '[PASS] Isolation agence B';

    -- TEST 4 : Technicien non autorise

    v_refuse := FALSE;

    BEGIN
        PERFORM dryft.tableau_bord_agence(v_jeton_tech);
    EXCEPTION
        WHEN insufficient_privilege THEN
            v_refuse := TRUE;
    END;

    IF NOT v_refuse THEN
        RAISE EXCEPTION 'TEST 4 FAILED';
    END IF;

    RAISE NOTICE '[PASS] Role non autorise refuse';

    -- TEST 5 : Session invalide

    v_refuse := FALSE;

    BEGIN
        PERFORM dryft.tableau_bord_agence(
            repeat('0', 64)
        );
    EXCEPTION
        WHEN insufficient_privilege THEN
            v_refuse := TRUE;
    END;

    IF NOT v_refuse THEN
        RAISE EXCEPTION 'TEST 5 FAILED';
    END IF;

    RAISE NOTICE '[PASS] Session invalide refusee';

    -- TEST 6 : Session revoquee

    PERFORM dryft.fermer_session(v_jeton_a);

    v_refuse := FALSE;

    BEGIN
        PERFORM dryft.tableau_bord_agence(v_jeton_a);
    EXCEPTION
        WHEN insufficient_privilege THEN
            v_refuse := TRUE;
    END;

    IF NOT v_refuse THEN
        RAISE EXCEPTION 'TEST 6 FAILED';
    END IF;

    RAISE NOTICE '[PASS] Session revoquee refusee';

    RESET ROLE;

    RAISE NOTICE 'SUCCESS: 6/6 TESTS PASSED';

END;
$$;

ROLLBACK;