#include "../include/structures.h"

static void vider_buffer(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {}
}

static void lire_chaine(const char *invite, char *dest, size_t taille) {
    printf("%s", invite);
    if (fgets(dest, (int)taille, stdin) != NULL) {
        dest[strcspn(dest, "\r\n")] = '\0';
    }
}

static void sauvegarde_auto(NoeudReservation *reservations, NoeudSalle *salles) {
    sauvegarder_reservations_fichier(reservations, FICHIER_RESERVATIONS);
    sauvegarder_tarifs_config(salles, FICHIER_TARIFS);
}

static NoeudSalle* initialiser_salles_par_defaut(NoeudSalle *salles) {
    if (salles != NULL) return salles;

    Salle s1 = {"Salle Atlas", 10, 25.0, "Projecteur 4K, Tableau blanc, Wi-Fi"};
    Salle s2 = {"Salle Carthage", 25, 45.0, "Visioconference, Ecran geant, Micros"};
    Salle s3 = {"Coworking Hub", 40, 15.0, "Prises multiples, Cafe, Wi-Fi fibre"};

    salles = ajouter_salle_liste(salles, s1);
    salles = ajouter_salle_liste(salles, s2);
    salles = ajouter_salle_liste(salles, s3);
    sauvegarder_tarifs_config(salles, FICHIER_TARIFS);
    return salles;
}

int main(void) {

    NoeudSalle *salles = charger_tarifs_config(NULL, FICHIER_TARIFS);
    salles = initialiser_salles_par_defaut(salles);
    NoeudReservation *reservations = charger_reservations_fichier(FICHIER_RESERVATIONS);

    FileDemandes file_attente;
    initialiser_file(&file_attente);

    PileHistorique pile_undo;
    initialiser_pile(&pile_undo);

    int choix = -1;
    printf("====================================================================\n");
    printf("  SYSTEME DE GESTION DE RESERVATIONS DE SALLES (C - Listes/File/Pile)\n");
    printf("====================================================================\n");

    while (choix != 0) {
        printf("\n--- MENU PRINCIPAL ---\n");
        printf("1.  Ajouter une salle\n");
        printf("2.  Afficher les salles (Liste Chainee)\n");
        printf("3.  Modifier le tarif horaire d'une salle & sauvegarder config (Tache 3)\n");
        printf("4.  Creer une reservation (avec verification conflit/capacite & calcul tarif)\n");
        printf("5.  Afficher toutes les reservations (Liste Chainee)\n");
        printf("6.  Annuler une reservation par ID\n");
        printf("7.  Generer une facture pour une reservation (Tache 4)\n");
        printf("8.  Ajouter une demande a la FILE d'attente (FIFO)\n");
        printf("9.  Traiter / Defiler la premiere demande de la FILE d'attente (FIFO)\n");
        printf("10. Afficher la FILE d'attente (FIFO)\n");
        printf("11. Annuler la derniere action / UNDO depuis la PILE (LIFO)\n");
        printf("12. Afficher la PILE d'historique (LIFO)\n");
        printf("13. Afficher les statistiques d'utilisation (Tache 5)\n");
        printf("0.  Quitter\n");
        printf("Votre choix : ");

        if (scanf("%d", &choix) != 1) {
            vider_buffer();
            printf("Entree invalide.\n");
            continue;
        }
        vider_buffer();

        switch (choix) {
            case 1: {
                Salle s;
                lire_chaine("Nom de la salle : ", s.nom, sizeof(s.nom));
                printf("Capacite maximale : ");
                scanf("%d", &s.capacite);
                printf("Tarif horaire : ");
                scanf("%lf", &s.tarif_horaire);
                vider_buffer();
                lire_chaine("Equipements : ", s.equipements, sizeof(s.equipements));

                if (rechercher_salle(salles, s.nom) != NULL) {
                    printf("Une salle avec ce nom existe deja.\n");
                } else {
                    salles = ajouter_salle_liste(salles, s);
                    sauvegarde_auto(reservations, salles);
                    printf("Salle ajoutee et configuration sauvegardee.\n");
                }
                break;
            }
            case 2:
                afficher_salles_liste(salles);
                break;

            case 3: {
                char nom_salle[MAX_STR];
                double nouveau_tarif;
                afficher_salles_liste(salles);
                lire_chaine("Nom de la salle dont le tarif est a modifier : ", nom_salle, sizeof(nom_salle));
                printf("Nouveau tarif horaire : ");
                scanf("%lf", &nouveau_tarif);
                vider_buffer();

                if (rechercher_salle(salles, nom_salle) != NULL && nouveau_tarif > 0.0) {
                    mettre_a_jour_tarif_salle(salles, nom_salle, nouveau_tarif);
                    sauvegarder_tarifs_config(salles, FICHIER_TARIFS);
                    printf("Tarif mis a jour et sauvegarde dans '%s'.\n", FICHIER_TARIFS);
                } else {
                    printf("Salle introuvable ou tarif invalide.\n");
                }
                break;
            }
            case 4: {
                Reservation r;
                memset(&r, 0, sizeof(Reservation));
                r.id = generer_prochain_id(reservations);
                lire_chaine("Nom du client : ", r.nom_client, sizeof(r.nom_client));
                afficher_salles_liste(salles);
                lire_chaine("Nom de la salle : ", r.salle, sizeof(r.salle));
                lire_chaine("Date (YYYY-MM-DD) : ", r.date, sizeof(r.date));
                printf("Heure debut (ex: 9.0 ou 14.5) : ");
                scanf("%lf", &r.heure_debut);
                printf("Heure fin (ex: 11.0 ou 16.0) : ");
                scanf("%lf", &r.heure_fin);
                printf("Nombre de personnes : ");
                scanf("%d", &r.nombre_personnes);
                vider_buffer();

                char err[256];
                if (valider_et_calculer_reservation(salles, reservations, &r, err, sizeof(err))) {
                    reservations = ajouter_reservation_liste(reservations, r);

                    empiler_action(&pile_undo, ACTION_AJOUT_RESERVATION, r);
                    sauvegarde_auto(reservations, salles);
                    printf("Reservation #%d CONFIRMEE ! Tarif calcule : %.2f\n", r.id, r.tarif);

                    char rep;
                    printf("Generer la facture maintenant ? (o/n) : ");
                    if (scanf(" %c", &rep) == 1 && (rep == 'o' || rep == 'O')) {
                        vider_buffer();
                        generer_facture_reservation(&r, DOSSIER_FACTURES);
                    } else {
                        vider_buffer();
                    }
                } else {
                    printf("Reservation refusee : %s\n", err);
                    char rep;
                    printf("Placer cette demande dans la FILE d'attente (FIFO) ? (o/n) : ");
                    if (scanf(" %c", &rep) == 1 && (rep == 'o' || rep == 'O')) {
                        vider_buffer();
                        enfiler_demande(&file_attente, r);
                        printf("Demande ajoutee en fin de FILE d'attente (FIFO).\n");
                    } else {
                        vider_buffer();
                    }
                }
                break;
            }
            case 5:
                afficher_reservations_liste(reservations);
                break;

            case 6: {
                int id_cible;
                afficher_reservations_liste(reservations);
                printf("ID de la reservation a annuler : ");
                scanf("%d", &id_cible);
                vider_buffer();

                Reservation avant_annul;
                if (annuler_reservation_liste(reservations, id_cible, &avant_annul)) {

                    empiler_action(&pile_undo, ACTION_ANNULATION_RESERVATION, avant_annul);
                    sauvegarde_auto(reservations, salles);
                    printf("Reservation #%d marquee comme ANNULEE.\n", id_cible);
                } else {
                    printf("Reservation #%d introuvable.\n", id_cible);
                }
                break;
            }
            case 7: {
                int id_fac;
                afficher_reservations_liste(reservations);
                printf("ID de la reservation pour generer la facture : ");
                scanf("%d", &id_fac);
                vider_buffer();

                NoeudReservation *cur = reservations;
                int trouve = 0;
                while (cur != NULL) {
                    if (cur->data.id == id_fac) {
                        generer_facture_reservation(&cur->data, DOSSIER_FACTURES);
                        trouve = 1;
                        break;
                    }
                    cur = cur->suivant;
                }
                if (!trouve) {
                    printf("Reservation #%d introuvable.\n", id_fac);
                }
                break;
            }
            case 8: {
                Reservation d;
                memset(&d, 0, sizeof(Reservation));
                d.id = generer_prochain_id(reservations);
                lire_chaine("Nom du client : ", d.nom_client, sizeof(d.nom_client));
                lire_chaine("Nom de la salle : ", d.salle, sizeof(d.salle));
                lire_chaine("Date (YYYY-MM-DD) : ", d.date, sizeof(d.date));
                printf("Heure debut : ");
                scanf("%lf", &d.heure_debut);
                printf("Heure fin : ");
                scanf("%lf", &d.heure_fin);
                printf("Nombre de personnes : ");
                scanf("%d", &d.nombre_personnes);
                vider_buffer();

                enfiler_demande(&file_attente, d);
                printf("Demande enfilee (FIFO) pour %s.\n", d.nom_client);
                break;
            }
            case 9: {

                Reservation d_traitee;
                if (defiler_demande(&file_attente, &d_traitee)) {
                    d_traitee.id = generer_prochain_id(reservations);
                    strcpy(d_traitee.statut, "");
                    char err[256];
                    if (valider_et_calculer_reservation(salles, reservations, &d_traitee, err, sizeof(err))) {
                        reservations = ajouter_reservation_liste(reservations, d_traitee);
                        empiler_action(&pile_undo, ACTION_AJOUT_RESERVATION, d_traitee);
                        sauvegarde_auto(reservations, salles);
                        printf("Demande de '%s' defilee et VALIDEE (ID #%d, Tarif: %.2f).\n",
                               d_traitee.nom_client, d_traitee.id, d_traitee.tarif);
                    } else {
                        printf("Demande de '%s' defilee mais REFUSEE : %s\n", d_traitee.nom_client, err);
                    }
                } else {
                    printf("La file d'attente est vide.\n");
                }
                break;
            }
            case 10:
                afficher_file_demandes(&file_attente);
                break;

            case 11: {

                TypeAction act;
                Reservation res_pile;
                if (depiler_action(&pile_undo, &act, &res_pile)) {
                    if (act == ACTION_AJOUT_RESERVATION) {
                        if (supprimer_reservation_par_id(&reservations, res_pile.id)) {
                            sauvegarde_auto(reservations, salles);
                            printf("UNDO (LIFO) : Ajout de la reservation #%d annule.\n", res_pile.id);
                        }
                    } else if (act == ACTION_ANNULATION_RESERVATION) {
                        NoeudReservation *cur = reservations;
                        while (cur != NULL) {
                            if (cur->data.id == res_pile.id) {
                                strcpy(cur->data.statut, res_pile.statut);
                                break;
                            }
                            cur = cur->suivant;
                        }
                        sauvegarde_auto(reservations, salles);
                        printf("UNDO (LIFO) : Annulation de la reservation #%d retablie.\n", res_pile.id);
                    }
                } else {
                    printf("La pile d'historique est vide, aucune action a annuler.\n");
                }
                break;
            }
            case 12:
                afficher_pile_historique(&pile_undo);
                break;

            case 13:
                afficher_statistiques(salles, reservations);
                break;

            case 0:
                printf("Fermeture de l'application et sauvegarde finale...\n");
                sauvegarde_auto(reservations, salles);
                break;

            default:
                printf("Choix invalide.\n");
                break;
        }
    }

    liberer_liste_salles(salles);
    liberer_liste_reservations(reservations);
    liberer_file(&file_attente);
    liberer_pile(&pile_undo);

    return 0;
}
