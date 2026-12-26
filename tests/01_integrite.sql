BEGIN;

DO $$
DECLARE
    v_agence INT;
    v_categorie INT;
    v_vehicule BIGINT;
    v_client BIGINT;
    v_reservation BIGINT;
    v_location BIGINT;
    v_facture BIGINT;
    suffixe TEXT := UPPER(SUBSTRING(MD5(
        clock_timestamp()::TEXT
    ), 1, 10));

BEGIN

    -- Temporary test data

    INSERT INTO dryft.agences (
        nom, ville, adresse, telephone
    )
    VALUES (
        'Agence Test', 'Casablanca',
        'Adresse Test', '0600000000'
    )
    RETURNING id INTO v_agence;

    SELECT id INTO v_categorie
    FROM dryft.categories_vehicules
    WHERE code = 'ECONOMIQUE';

    INSERT INTO dryft.vehicules (
        immatriculation, marque, modele, annee,
        kilometrage, statut, agence_id, categorie_id
    )
    VALUES (
        'TEST-' || suffixe,
        'Toyota', 'Yaris', 2025,
        10000, 'DISPONIBLE', v_agence, v_categorie
    )
    RETURNING id INTO v_vehicule;

    INSERT INTO dryft.clients (
        nom, prenom, cin, numero_permis,
        date_expiration_permis, telephone,
        date_naissance
    )
    VALUES (
        'Test', 'Client',
        'T' || suffixe,
        'P' || suffixe,
        CURRENT_DATE + 365,
        '0600000000',
        DATE '1990-01-01'
    )
    RETURNING id INTO v_client;

    INSERT INTO dryft.reservations (
        client_id, vehicule_id,
        date_debut, date_fin, statut
    )
    VALUES (
        v_client, v_vehicule,
        NOW() - INTERVAL '3 days',
        NOW() - INTERVAL '1 day',
        'CONVERTIE'
    )
    RETURNING id INTO v_reservation;

    RAISE NOTICE 'TEST 1 PASSED: Creation des donnees';


    -- Test 2: Overlapping reservations

    BEGIN

        INSERT INTO dryft.reservations (
            client_id, vehicule_id,
            date_debut, date_fin, statut
        )
        VALUES (
            v_client, v_vehicule,
            NOW() - INTERVAL '2 days',
            NOW(),
            'CONFIRMEE'
        );

        RAISE EXCEPTION 'TEST 2 FAILED';

    EXCEPTION
        WHEN exclusion_violation THEN
            RAISE NOTICE 'TEST 2 PASSED: Double reservation bloquee';
    END;


    -- Create an active rental

    INSERT INTO dryft.locations (
        numero_contrat, reservation_id, vehicule_id,
        date_depart, km_depart, statut,
        tarif_journalier, forfait_km,
        prix_km_supplementaire
    )
    VALUES (
        'CTR-' || suffixe,
        v_reservation, v_vehicule,
        NOW() - INTERVAL '3 days',
        10000, 'ACTIVE',
        25000, 200, 150
    )
    RETURNING id INTO v_location;


    -- Test 3: Invoice an active rental

    BEGIN

        INSERT INTO dryft.factures (
            numero_facture, location_id, montant_base
        )
        VALUES (
            'FAC-' || suffixe,
            v_location, 75000
        );

        RAISE EXCEPTION 'TEST 3 FAILED';

    EXCEPTION
        WHEN check_violation THEN
            RAISE NOTICE 'TEST 3 PASSED: Facturation prematuree bloquee';
    END;


    -- Test 4: Maintenance during active rental

    BEGIN

        INSERT INTO dryft.maintenances (
            vehicule_id, type_maintenance,
            description, date_prevue,
            date_debut, statut
        )
        VALUES (
            v_vehicule, 'PREVENTIVE',
            'Vidange test', CURRENT_DATE,
            NOW(), 'EN_COURS'
        );

        RAISE EXCEPTION 'TEST 4 FAILED';

    EXCEPTION
        WHEN check_violation THEN
            RAISE NOTICE 'TEST 4 PASSED: Conflit maintenance bloque';
    END;


    -- Close rental and create invoice

    UPDATE dryft.locations
    SET statut = 'CLOTUREE',
        date_retour_reelle = NOW(),
        km_retour = 10500
    WHERE id = v_location;

    INSERT INTO dryft.factures (
        numero_facture, location_id, montant_base
    )
    VALUES (
        'FAC-' || suffixe,
        v_location, 75000
    )
    RETURNING id INTO v_facture;

    RAISE NOTICE 'TEST 5 PASSED: Facture creee';


    -- Test 6: Partial payment

    INSERT INTO dryft.paiements (
        facture_id, montant, mode_paiement
    )
    VALUES (
        v_facture, 30000, 'ESPECES'
    );

    IF (
        SELECT statut
        FROM dryft.v_factures_paiement
        WHERE id = v_facture
    ) IS DISTINCT FROM 'PARTIELLEMENT_PAYEE' THEN

        RAISE EXCEPTION 'TEST 6 FAILED';

    END IF;

    RAISE NOTICE 'TEST 6 PASSED: Paiement partiel';


    -- Test 7: Overpayment

    BEGIN

        INSERT INTO dryft.paiements (
            facture_id, montant, mode_paiement
        )
        VALUES (
            v_facture, 50000, 'ESPECES'
        );

        RAISE EXCEPTION 'TEST 7 FAILED';

    EXCEPTION
        WHEN check_violation THEN
            RAISE NOTICE 'TEST 7 PASSED: Surpaiement bloque';
    END;


    -- Test 8: Complete payment

    INSERT INTO dryft.paiements (
        facture_id, montant, mode_paiement
    )
    VALUES (
        v_facture, 45000, 'CARTE_BANCAIRE'
    );

    IF (
        SELECT statut
        FROM dryft.v_factures_paiement
        WHERE id = v_facture
    ) IS DISTINCT FROM 'PAYEE' THEN

        RAISE EXCEPTION 'TEST 8 FAILED';

    END IF;

    RAISE NOTICE 'TEST 8 PASSED: Paiement complet';


    -- Test 9: Audit log

    IF NOT EXISTS (
        SELECT 1
        FROM dryft.journal_audit
        WHERE entite = 'factures'
        AND entite_id = v_facture::TEXT
        AND action = 'INSERT'
    ) THEN

        RAISE EXCEPTION 'TEST 9 FAILED';

    END IF;

    RAISE NOTICE 'TEST 9 PASSED: Journal audit';


    -- Test 10: Audit access protection

    IF has_table_privilege(
        'dryft_app', 'dryft.journal_audit', 'INSERT'
    ) OR has_table_privilege(
        'dryft_app', 'dryft.journal_audit', 'UPDATE'
    ) OR has_table_privilege(
        'dryft_app', 'dryft.journal_audit', 'DELETE'
    ) THEN

        RAISE EXCEPTION 'TEST 10 FAILED';

    END IF;

    RAISE NOTICE 'TEST 10 PASSED: Protection du journal';

    RAISE NOTICE 'SUCCESS: 10/10 TESTS PASSED';

END;
$$;

ROLLBACK;