#include "../include/structures.h"

void mettre_a_jour_tarif_salle(NoeudSalle *salles, const char *nom_salle, double nouveau_tarif) {
    NoeudSalle *s = rechercher_salle(salles, nom_salle);
    if (s != NULL && nouveau_tarif > 0.0) {
        s->data.tarif_horaire = nouveau_tarif;
    }
}

void sauvegarder_tarifs_config(NoeudSalle *salles, const char *chemin_fichier) {
    FILE *f = fopen(chemin_fichier, "w");
    if (!f) {
        perror("Erreur ouverture fichier de configuration des tarifs");
        return;
    }
    fprintf(f, "# Configuration des salles et tarifs horaires\n");
    fprintf(f, "# Format: nom|capacite|tarif_horaire|equipements\n");

    NoeudSalle *courant = salles;
    while (courant != NULL) {
        fprintf(f, "%s|%d|%.2f|%s\n",
                courant->data.nom,
                courant->data.capacite,
                courant->data.tarif_horaire,
                courant->data.equipements);
        courant = courant->suivant;
    }
    fclose(f);
}

NoeudSalle* charger_tarifs_config(NoeudSalle *tete_salles, const char *chemin_fichier) {
    FILE *f = fopen(chemin_fichier, "r");
    if (!f) {
        return tete_salles;
    }
    char ligne[512];
    while (fgets(ligne, sizeof(ligne), f) != NULL) {
        ligne[strcspn(ligne, "\r\n")] = '\0';
        if (ligne[0] == '\0' || ligne[0] == '#') continue;

        Salle s;
        char *p1 = strtok(ligne, "|");
        char *p2 = strtok(NULL, "|");
        char *p3 = strtok(NULL, "|");
        char *p4 = strtok(NULL, "|");
        if (p1 && p2 && p3) {
            strncpy(s.nom, p1, MAX_STR - 1);
            s.nom[MAX_STR - 1] = '\0';
            s.capacite = atoi(p2);
            s.tarif_horaire = atof(p3);
            if (p4) {
                strncpy(s.equipements, p4, MAX_EQUIP - 1);
                s.equipements[MAX_EQUIP - 1] = '\0';
            } else {
                strcpy(s.equipements, "Standard");
            }

            NoeudSalle *existante = rechercher_salle(tete_salles, s.nom);
            if (existante != NULL) {
                existante->data.capacite = s.capacite;
                existante->data.tarif_horaire = s.tarif_horaire;
                strcpy(existante->data.equipements, s.equipements);
            } else {
                tete_salles = ajouter_salle_liste(tete_salles, s);
            }
        }
    }
    fclose(f);
    return tete_salles;
}

int generer_facture_reservation(const Reservation *r, const char *dossier) {
    if (!r) return 0;

#ifdef _WIN32
    char cmd_mkdir[256];
    snprintf(cmd_mkdir, sizeof(cmd_mkdir), "if not exist \"%s\" mkdir \"%s\"", dossier, dossier);
    system(cmd_mkdir);
#else
    char cmd_mkdir[256];
    snprintf(cmd_mkdir, sizeof(cmd_mkdir), "mkdir -p \"%s\"", dossier);
    system(cmd_mkdir);
#endif

    Facture fac;
    fac.id_reservation = r->id;
    strncpy(fac.client, r->nom_client, MAX_STR - 1);
    fac.client[MAX_STR - 1] = '\0';
    strncpy(fac.salle, r->salle, MAX_STR - 1);
    fac.salle[MAX_STR - 1] = '\0';
    strncpy(fac.date, r->date, 15);
    fac.date[15] = '\0';
    fac.duree = r->heure_fin - r->heure_debut;
    fac.montant = r->tarif;

    char client_safe[MAX_STR];
    strncpy(client_safe, fac.client, MAX_STR - 1);
    client_safe[MAX_STR - 1] = '\0';
    for (size_t i = 0; client_safe[i] != '\0'; i++) {
        if (client_safe[i] == ' ' || client_safe[i] == '/' || client_safe[i] == '\\') {
            client_safe[i] = '_';
        }
    }

    char chemin_facture[300];
    snprintf(chemin_facture, sizeof(chemin_facture), "%s/facture_%d_%s.txt",
             dossier, fac.id_reservation, client_safe);

    FILE *f = fopen(chemin_facture, "w");
    if (!f) {
        perror("Erreur lors de la creation du fichier facture");
        return 0;
    }

    fprintf(f, "========================================\n");
    fprintf(f, "           FACTURE DE RESERVATION        \n");
    fprintf(f, "========================================\n");
    fprintf(f, "Reference Reservation : #%d\n", fac.id_reservation);
    fprintf(f, "Client                : %s\n", fac.client);
    fprintf(f, "Salle                 : %s\n", fac.salle);
    fprintf(f, "Date                  : %s\n", fac.date);
    fprintf(f, "Duree                 : %.2f heure(s)\n", fac.duree);
    fprintf(f, "Montant               : %.2f DT\n", fac.montant);
    fprintf(f, "========================================\n");

    fclose(f);
    printf("Facture generee avec succes : %s\n", chemin_facture);
    return 1;
}

typedef struct {
    char nom_salle[MAX_STR];
    double chiffre_affaires;
    int nb_reservations;
} StatSalle;

typedef struct {
    char mois[8];
    int compteur;
} StatMois;

void afficher_statistiques(NoeudSalle *salles, NoeudReservation *reservations) {
    printf("\n==================== MODULE DE STATISTIQUES ====================\n");

    int nb_salles = 0;
    NoeudSalle *s_cur = salles;
    while (s_cur != NULL) {
        nb_salles++;
        s_cur = s_cur->suivant;
    }

    if (nb_salles == 0) {
        printf("Aucune salle disponible pour calculer les statistiques.\n");
        return;
    }

    StatSalle *stats_salles = (StatSalle*)calloc((size_t)nb_salles, sizeof(StatSalle));
    if (!stats_salles) return;

    s_cur = salles;
    int idx = 0;
    while (s_cur != NULL) {
        strcpy(stats_salles[idx].nom_salle, s_cur->data.nom);
        stats_salles[idx].chiffre_affaires = 0.0;
        stats_salles[idx].nb_reservations = 0;
        idx++;
        s_cur = s_cur->suivant;
    }

    int cap_mois = 12, nb_mois = 0;
    StatMois *stats_mois = (StatMois*)malloc((size_t)cap_mois * sizeof(StatMois));

    NoeudReservation *r_cur = reservations;
    while (r_cur != NULL) {
        if (strcmp(r_cur->data.statut, "ANNULEE") != 0) {

            for (int i = 0; i < nb_salles; i++) {
                if (strcmp(stats_salles[i].nom_salle, r_cur->data.salle) == 0) {
                    stats_salles[i].chiffre_affaires += r_cur->data.tarif;
                    stats_salles[i].nb_reservations += 1;
                    break;
                }
            }

            if (strlen(r_cur->data.date) >= 7) {
                char mois_courant[8];
                strncpy(mois_courant, r_cur->data.date, 7);
                mois_courant[7] = '\0';

                int trouve_mois = 0;
                for (int m = 0; m < nb_mois; m++) {
                    if (strcmp(stats_mois[m].mois, mois_courant) == 0) {
                        stats_mois[m].compteur++;
                        trouve_mois = 1;
                        break;
                    }
                }
                if (!trouve_mois && stats_mois) {
                    if (nb_mois >= cap_mois) {
                        cap_mois *= 2;
                        StatMois *tmp = (StatMois*)realloc(stats_mois, (size_t)cap_mois * sizeof(StatMois));
                        if (tmp) stats_mois = tmp;
                    }
                    strcpy(stats_mois[nb_mois].mois, mois_courant);
                    stats_mois[nb_mois].compteur = 1;
                    nb_mois++;
                }
            }
        }
        r_cur = r_cur->suivant;
    }

    printf("\n1) Chiffre d'affaires par salle :\n");
    for (int i = 0; i < nb_salles; i++) {
        printf("   - %-18s : %8.2f DT (%d reservation(s))\n",
               stats_salles[i].nom_salle,
               stats_salles[i].chiffre_affaires,
               stats_salles[i].nb_reservations);
    }

    printf("\n2) Nombre de reservations par mois :\n");
    if (nb_mois == 0) {
        printf("   Aucune reservation active.\n");
    } else {
        for (int m = 0; m < nb_mois; m++) {
            printf("   - Mois %s : %d reservation(s)\n", stats_mois[m].mois, stats_mois[m].compteur);
        }
    }

    for (int i = 0; i < nb_salles - 1; i++) {
        for (int j = i + 1; j < nb_salles; j++) {
            if (stats_salles[j].nb_reservations > stats_salles[i].nb_reservations) {
                StatSalle tmp = stats_salles[i];
                stats_salles[i] = stats_salles[j];
                stats_salles[j] = tmp;
            }
        }
    }

    printf("\n3) Salles les plus populaires (classement par nb de reservations) :\n");
    int rang = 1;
    for (int i = 0; i < nb_salles; i++) {
        printf("   #%d %-18s -> %d reservation(s) (CA: %.2f DT)\n",
               rang++,
               stats_salles[i].nom_salle,
               stats_salles[i].nb_reservations,
               stats_salles[i].chiffre_affaires);
    }

    free(stats_salles);
    free(stats_mois);
    printf("================================================================\n");
}

void sauvegarder_reservations_fichier(NoeudReservation *tete, const char *chemin_fichier) {
    FILE *f = fopen(chemin_fichier, "w");
    if (!f) {
        perror("Erreur lors de la sauvegarde des reservations");
        return;
    }

    NoeudReservation *courant = tete;
    while (courant != NULL) {
        fprintf(f, "%d|%s|%s|%s|%.2f|%.2f|%d|%.2f|%s\n",
                courant->data.id,
                courant->data.nom_client,
                courant->data.salle,
                courant->data.date,
                courant->data.heure_debut,
                courant->data.heure_fin,
                courant->data.nombre_personnes,
                courant->data.tarif,
                courant->data.statut);
        courant = courant->suivant;
    }
    fclose(f);
}

NoeudReservation* charger_reservations_fichier(const char *chemin_fichier) {
    FILE *f = fopen(chemin_fichier, "r");
    if (!f) {
        return NULL;
    }
    NoeudReservation *tete = NULL;
    char ligne[512];
    while (fgets(ligne, sizeof(ligne), f) != NULL) {
        ligne[strcspn(ligne, "\r\n")] = '\0';
        if (ligne[0] == '\0' || ligne[0] == '#') continue;

        Reservation r;
        char *tok1 = strtok(ligne, "|");
        char *tok2 = strtok(NULL, "|");
        char *tok3 = strtok(NULL, "|");
        char *tok4 = strtok(NULL, "|");
        char *tok5 = strtok(NULL, "|");
        char *tok6 = strtok(NULL, "|");
        char *tok7 = strtok(NULL, "|");
        char *tok8 = strtok(NULL, "|");
        char *tok9 = strtok(NULL, "|");

        if (tok1 && tok2 && tok3 && tok4 && tok5 && tok6 && tok7 && tok8 && tok9) {
            r.id = atoi(tok1);
            strncpy(r.nom_client, tok2, MAX_STR - 1);
            r.nom_client[MAX_STR - 1] = '\0';
            strncpy(r.salle, tok3, MAX_STR - 1);
            r.salle[MAX_STR - 1] = '\0';
            strncpy(r.date, tok4, 15);
            r.date[15] = '\0';
            r.heure_debut = atof(tok5);
            r.heure_fin = atof(tok6);
            r.nombre_personnes = atoi(tok7);
            r.tarif = atof(tok8);
            strncpy(r.statut, tok9, 23);
            r.statut[23] = '\0';

            tete = ajouter_reservation_liste(tete, r);
        }
    }
    fclose(f);
    return tete;
}
