BEGIN;

DO $$
DECLARE
    v_role_id INTEGER;

    v_email TEXT;
    v_password TEXT;
    v_jeton TEXT;
    v_suffixe TEXT;

    v_client_id BIGINT;
    v_vehicule_id BIGINT;
    v_reservation_id BIGINT;
    v_agence_id INTEGER;

    v_depart DATE;
    v_retour DATE;

    v_debut TIMESTAMPTZ;
    v_fin TIMESTAMPTZ;

    v_naissance_24 DATE;
    v_naissance_25 DATE;
    v_expiration DATE;

    v_refuse BOOLEAN;

BEGIN

    -- Selection d'un vehicule PREMIUM

    SELECT v.id, v.agence_id
    INTO v_vehicule_id, v_agence_id
    FROM dryft.vehicules v
    JOIN dryft.categories_vehicules c
        ON c.id = v.categorie_id
    WHERE c.code = 'PREMIUM'
      AND v.statut = 'DISPONIBLE'
    ORDER BY v.id
    LIMIT 1;

    IF NOT FOUND THEN
        RAISE EXCEPTION 'Aucun vehicule PREMIUM disponible';
    END IF;


    -- Dates de reservation

    v_depart := CURRENT_DATE + 10;
    v_retour := v_depart + 2;

    v_debut := (v_depart + TIME '10:00')
        AT TIME ZONE 'Africa/Casablanca';

    v_fin := (v_retour + TIME '10:00')
        AT TIME ZONE 'Africa/Casablanca';

    v_naissance_24 :=
        (v_depart - INTERVAL '24 years')::DATE;

    v_naissance_25 :=
        (v_depart - INTERVAL '25 years')::DATE;

    v_expiration := v_retour + 365;


    -- Administrateur temporaire

    SELECT id INTO v_role_id
    FROM dryft.roles
    WHERE code = 'ADMIN';

    v_suffixe := txid_current()::TEXT;

    v_email := 'test.eligibilite.' ||
        v_suffixe || '@dryft.local';

    v_password := encode(
        dryft_crypto.gen_random_bytes(20),
        'hex'
    );

    INSERT INTO dryft.utilisateurs (
        nom, prenom, email,
        mot_de_passe_hash, role_id
    )
    VALUES (
        'Test', 'DRYFT', v_email,
        dryft_crypto.crypt(
            v_password,
            dryft_crypto.gen_salt('bf', 10)
        ),
        v_role_id
    );


    SET LOCAL ROLE dryft_app;

    SELECT s.jeton INTO v_jeton
    FROM dryft.ouvrir_session(
        v_email, v_password
    ) s;


    -- TEST 1 : date de naissance obligatoire

    v_refuse := FALSE;

    BEGIN

        PERFORM dryft.enregistrer_client(
            v_jeton, NULL,
            'Test', 'Client',
            'ELG' || v_suffixe,
            'PER' || v_suffixe,
            v_expiration,
            '0600000000',
            NULL, NULL, NULL::DATE
        );

    EXCEPTION
        WHEN check_violation THEN

            v_refuse :=
                position('Date de naissance' IN SQLERRM) > 0;

    END;

    IF NOT v_refuse THEN
        RAISE EXCEPTION 'TEST 1 FAILED';
    END IF;

    RAISE NOTICE '[PASS] Date de naissance obligatoire';


    -- TEST 2 : creation et consultation du client

    v_client_id := dryft.enregistrer_client(
        v_jeton, NULL,
        'Test', 'Client',
        'ELG' || v_suffixe,
        'PER' || v_suffixe,
        v_expiration,
        '0600000000',
        NULL, NULL, v_naissance_24
    );

    IF NOT EXISTS (
        SELECT 1
        FROM dryft.lister_clients(
            v_jeton, v_client_id
        ) c
        WHERE c.date_naissance = v_naissance_24
    ) THEN
        RAISE EXCEPTION 'TEST 2 FAILED';
    END IF;

    RAISE NOTICE '[PASS] Date de naissance enregistree';


    -- TEST 3 : age insuffisant

    v_refuse := FALSE;

    BEGIN

        PERFORM dryft.creer_reservation(
            v_jeton,
            v_client_id,
            v_vehicule_id,
            v_debut,
            v_fin,
            v_agence_id,
            v_agence_id
        );

    EXCEPTION
        WHEN raise_exception THEN

            v_refuse :=
                position('Age insuffisant' IN SQLERRM) > 0;

    END;

    IF NOT v_refuse THEN
        RAISE EXCEPTION 'TEST 3 FAILED';
    END IF;

    RAISE NOTICE '[PASS] Reservation PREMIUM refusee a 24 ans';


    -- TEST 4 : ancienne signature de reservation

    v_refuse := FALSE;

    BEGIN

        PERFORM dryft.creer_reservation(
            v_jeton,
            v_client_id,
            v_vehicule_id,
            v_debut,
            v_fin
        );

    EXCEPTION
        WHEN raise_exception THEN

            v_refuse :=
                position('Age insuffisant' IN SQLERRM) > 0;

    END;

    IF NOT v_refuse THEN
        RAISE EXCEPTION 'TEST 4 FAILED';
    END IF;

    RAISE NOTICE '[PASS] Ancienne fonction egalement protegee';


    -- Client de 25 ans avec permis expirant trop tot

    PERFORM dryft.enregistrer_client(
        v_jeton, v_client_id,
        'Test', 'Client',
        'ELG' || v_suffixe,
        'PER' || v_suffixe,
        v_retour - 1,
        '0600000000',
        NULL, NULL, v_naissance_25
    );


    -- TEST 5 : permis non valide jusqu'au retour

    v_refuse := FALSE;

    BEGIN

        PERFORM dryft.creer_reservation(
            v_jeton,
            v_client_id,
            v_vehicule_id,
            v_debut,
            v_fin,
            v_agence_id,
            v_agence_id
        );

    EXCEPTION
        WHEN raise_exception THEN

            v_refuse :=
                position('Permis de conduire' IN SQLERRM) > 0;

    END;

    IF NOT v_refuse THEN
        RAISE EXCEPTION 'TEST 5 FAILED';
    END IF;

    RAISE NOTICE '[PASS] Reservation refusee pour permis invalide';


    -- TEST 6 : client eligible

    PERFORM dryft.enregistrer_client(
        v_jeton, v_client_id,
        'Test', 'Client',
        'ELG' || v_suffixe,
        'PER' || v_suffixe,
        v_expiration,
        '0600000000',
        NULL, NULL, v_naissance_25
    );

    v_reservation_id := dryft.creer_reservation(
        v_jeton,
        v_client_id,
        v_vehicule_id,
        v_debut,
        v_fin,
        v_agence_id,
        v_agence_id
    );

    IF v_reservation_id IS NULL
       OR v_reservation_id <= 0 THEN

        RAISE EXCEPTION 'TEST 6 FAILED';

    END IF;

    RAISE NOTICE '[PASS] Reservation PREMIUM acceptee a 25 ans';

    RESET ROLE;

    RAISE NOTICE 'SUCCESS: 6/6 TESTS PASSED';

END;
$$;

ROLLBACK;