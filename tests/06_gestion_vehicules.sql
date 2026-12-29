BEGIN;

DO $$
DECLARE

    v_suffix TEXT := replace(gen_random_uuid()::TEXT, '-', '');

    v_email_admin TEXT;
    v_email_agent TEXT;

    v_jeton_admin TEXT;
    v_jeton_agent TEXT;

    v_admin BIGINT;
    v_role_admin INTEGER;
    v_role_agent INTEGER;

    v_agence INTEGER;
    v_vehicule BIGINT;
    v_maintenance BIGINT;

    v_immatriculation TEXT;

BEGIN

    -- Preparation des donnees temporaires

    v_email_admin := 'test-admin-' || v_suffix || '@dryft.local';
    v_email_agent := 'test-agent-' || v_suffix || '@dryft.local';

    v_immatriculation := 'TEST-' || upper(left(v_suffix, 20));

    SELECT id INTO v_agence
    FROM dryft.agences
    WHERE actif = TRUE
    ORDER BY id
    LIMIT 1;

    SELECT id INTO v_role_admin
    FROM dryft.roles
    WHERE code = 'ADMIN';

    SELECT id INTO v_role_agent
    FROM dryft.roles
    WHERE code = 'AGENT_LOCATION';


    INSERT INTO dryft.utilisateurs (
        nom,
        prenom,
        email,
        mot_de_passe_hash,
        role_id
    )
    VALUES (
        'TEST',
        'Admin',
        v_email_admin,
        dryft_crypto.crypt(
            'DryftTest2026!',
            dryft_crypto.gen_salt('bf')
        ),
        v_role_admin
    )
    RETURNING id INTO v_admin;


    INSERT INTO dryft.utilisateurs (
        nom,
        prenom,
        email,
        mot_de_passe_hash,
        role_id
    )
    VALUES (
        'TEST',
        'Agent',
        v_email_agent,
        dryft_crypto.crypt(
            'DryftTest2026!',
            dryft_crypto.gen_salt('bf')
        ),
        v_role_agent
    );


    SELECT jeton
    INTO v_jeton_admin

    FROM dryft.ouvrir_session(
        v_email_admin,
        'DryftTest2026!'
    );


    SELECT jeton
    INTO v_jeton_agent

    FROM dryft.ouvrir_session(
        v_email_agent,
        'DryftTest2026!'
    );


    -- TEST 1 : Creation

    v_vehicule := dryft.enregistrer_vehicule(
        v_jeton_admin,
        NULL,
        v_immatriculation,
        'Toyota',
        'Yaris',
        2025,
        10000,
        v_agence,
        'ECONOMIQUE'
    );

    IF NOT EXISTS (
        SELECT 1
        FROM dryft.vehicules
        WHERE id = v_vehicule
          AND statut = 'DISPONIBLE'
          AND kilometrage = 10000
    ) THEN
        RAISE EXCEPTION 'TEST 1 FAILED';
    END IF;

    RAISE NOTICE '[PASS] Creation vehicule';


    -- TEST 2 : Modification

    PERFORM dryft.enregistrer_vehicule(
        v_jeton_admin,
        v_vehicule,
        v_immatriculation,
        'Toyota',
        'Yaris Hybrid',
        2025,
        11000,
        v_agence,
        'ECONOMIQUE'
    );

    IF NOT EXISTS (
        SELECT 1
        FROM dryft.vehicules
        WHERE id = v_vehicule
          AND modele = 'Yaris Hybrid'
          AND kilometrage = 11000
    ) THEN
        RAISE EXCEPTION 'TEST 2 FAILED';
    END IF;

    RAISE NOTICE '[PASS] Modification vehicule';


    -- TEST 3 : Immatriculation dupliquee

    BEGIN

        PERFORM dryft.enregistrer_vehicule(
            v_jeton_admin,
            NULL,
            v_immatriculation,
            'Renault',
            'Clio',
            2025,
            5000,
            v_agence,
            'ECONOMIQUE'
        );

        RAISE EXCEPTION 'TEST 3 FAILED';

    EXCEPTION
        WHEN unique_violation THEN
            RAISE NOTICE '[PASS] Double immatriculation refusee';
    END;


    -- TEST 4 : Diminution du kilometrage

    BEGIN

        PERFORM dryft.enregistrer_vehicule(
            v_jeton_admin,
            v_vehicule,
            v_immatriculation,
            'Toyota',
            'Yaris Hybrid',
            2025,
            5000,
            v_agence,
            'ECONOMIQUE'
        );

        RAISE EXCEPTION 'TEST 4 FAILED';

    EXCEPTION
        WHEN raise_exception THEN

            IF SQLERRM <>
                'Le kilometrage ne peut pas diminuer'
            THEN
                RAISE;
            END IF;

            RAISE NOTICE '[PASS] Diminution kilometrage refusee';
    END;


    -- TEST 5 : Categorie invalide

    BEGIN

        PERFORM dryft.enregistrer_vehicule(
            v_jeton_admin,
            NULL,
            'INVALIDE-' || left(v_suffix, 10),
            'Toyota',
            'Yaris',
            2025,
            10000,
            v_agence,
            'INCONNUE'
        );

        RAISE EXCEPTION 'TEST 5 FAILED';

    EXCEPTION
        WHEN raise_exception THEN

            IF SQLERRM <> 'Categorie introuvable' THEN
                RAISE;
            END IF;

            RAISE NOTICE '[PASS] Categorie invalide refusee';
    END;


    -- TEST 6 : Session invalide

    BEGIN

        PERFORM dryft.enregistrer_vehicule(
            'invalide',
            NULL,
            v_immatriculation,
            'Toyota',
            'Yaris',
            2025,
            10000,
            v_agence,
            'ECONOMIQUE'
        );

        RAISE EXCEPTION 'TEST 6 FAILED';

    EXCEPTION
        WHEN insufficient_privilege THEN
            RAISE NOTICE '[PASS] Session invalide refusee';
    END;


    -- TEST 7 : Agent non autorise

    BEGIN

        PERFORM dryft.enregistrer_vehicule(
            v_jeton_agent,
            v_vehicule,
            v_immatriculation,
            'Toyota',
            'Yaris',
            2025,
            12000,
            v_agence,
            'ECONOMIQUE'
        );

        RAISE EXCEPTION 'TEST 7 FAILED';

    EXCEPTION
        WHEN insufficient_privilege THEN
            RAISE NOTICE '[PASS] Agent non autorise refuse';
    END;


    -- TEST 8 : Maintenance planifiee

    INSERT INTO dryft.maintenances (
        vehicule_id,
        type_maintenance,
        description,
        date_prevue,
        statut
    )
    VALUES (
        v_vehicule,
        'PREVENTIVE',
        'Maintenance temporaire de test',
        CURRENT_DATE + 1,
        'PLANIFIEE'
    )
    RETURNING id INTO v_maintenance;


    BEGIN

        PERFORM dryft.mettre_vehicule_hors_service(
            v_jeton_admin,
            v_vehicule
        );

        RAISE EXCEPTION 'TEST 8 FAILED';

    EXCEPTION
        WHEN raise_exception THEN

            IF SQLERRM <>
                'Vehicule engage : mise hors service impossible'
            THEN
                RAISE;
            END IF;

            RAISE NOTICE '[PASS] Vehicule engage protege';
    END;


    -- Annulation de la maintenance temporaire

    UPDATE dryft.maintenances
    SET statut = 'ANNULEE'
    WHERE id = v_maintenance;


    -- TEST 9 : Mise hors service

    PERFORM dryft.mettre_vehicule_hors_service(
        v_jeton_admin,
        v_vehicule
    );

    IF NOT EXISTS (
        SELECT 1
        FROM dryft.vehicules
        WHERE id = v_vehicule
          AND statut = 'HORS_SERVICE'
    ) THEN
        RAISE EXCEPTION 'TEST 9 FAILED';
    END IF;

    RAISE NOTICE '[PASS] Mise hors service';


    -- TEST 10 : Audit

    IF (
        SELECT COUNT(*)
        FROM dryft.journal_audit
        WHERE utilisateur_id = v_admin
          AND entite = 'vehicules'
          AND entite_id = v_vehicule::TEXT
          AND action IN (
              'VEHICULE_CREATION',
              'VEHICULE_MODIFICATION',
              'VEHICULE_HORS_SERVICE'
          )
    ) <> 3 THEN

        RAISE EXCEPTION 'TEST 10 FAILED';

    END IF;

    RAISE NOTICE '[PASS] Journalisation des operations';

    RAISE NOTICE 'SUCCESS: 10/10 TESTS PASSED';

END;
$$;

ROLLBACK;