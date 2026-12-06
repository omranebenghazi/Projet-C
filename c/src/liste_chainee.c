#include "../include/structures.h"

NoeudSalle* ajouter_salle_liste(NoeudSalle *tete, Salle s) {

    NoeudSalle *nouveau = (NoeudSalle*)malloc(sizeof(NoeudSalle));
    if (!nouveau) {
        fprintf(stderr, "Erreur d'allocation memoire pour une Salle.\n");
        return tete;
    }
    nouveau->data = s;
    nouveau->suivant = tete;
    return nouveau;
}

NoeudSalle* rechercher_salle(NoeudSalle *tete, const char *nom_salle) {
    NoeudSalle *courant = tete;
    while (courant != NULL) {
        if (strcmp(courant->data.nom, nom_salle) == 0) {
            return courant;
        }
        courant = courant->suivant;
    }
    return NULL;
}

void afficher_salles_liste(NoeudSalle *tete) {
    printf("\n--- LISTE DES SALLES (Liste Chainee) ---\n");
    if (tete == NULL) {
        printf("Aucune salle enregistree.\n");
        return;
    }
    NoeudSalle *courant = tete;
    int idx = 1;
    while (courant != NULL) {
        printf("%d. Salle: %-18s | Capacite: %2d pers. | Tarif: %6.2f DT/h | Equipements: %s\n",
               idx++,
               courant->data.nom,
               courant->data.capacite,
               courant->data.tarif_horaire,
               courant->data.equipements);
        courant = courant->suivant;
    }
}

void liberer_liste_salles(NoeudSalle *tete) {
    NoeudSalle *courant = tete;
    while (courant != NULL) {
        NoeudSalle *temp = courant->suivant;
        free(courant);
        courant = temp;
    }
}

NoeudReservation* ajouter_reservation_liste(NoeudReservation *tete, Reservation r) {

    NoeudReservation *nouveau = (NoeudReservation*)malloc(sizeof(NoeudReservation));
    if (!nouveau) {
        fprintf(stderr, "Erreur d'allocation memoire pour une Reservation.\n");
        return tete;
    }
    nouveau->data = r;
    nouveau->suivant = tete;
    return nouveau;
}

int generer_prochain_id(NoeudReservation *tete) {
    int max_id = 0;

    NoeudReservation *courant = tete;
    while (courant != NULL) {
        if (courant->data.id > max_id) {
            max_id = courant->data.id;
        }
        courant = courant->suivant;
    }
    return max_id + 1;
}

int verifier_chevauchement(NoeudReservation *tete, const char *salle, const char *date,
                          double debut, double fin, int ignore_id) {

    NoeudReservation *courant = tete;
    while (courant != NULL) {
        if (courant->data.id != ignore_id &&
            strcmp(courant->data.statut, "ANNULEE") != 0 &&
            strcmp(courant->data.salle, salle) == 0 &&
            strcmp(courant->data.date, date) == 0) {

            if (debut < courant->data.heure_fin && fin > courant->data.heure_debut) {
                return 1;
            }
        }
        courant = courant->suivant;
    }
    return 0;
}

int valider_et_calculer_reservation(NoeudSalle *salles, NoeudReservation *reservations,
                                    Reservation *r, char *message_erreur, size_t taille_msg) {
    if (r->heure_fin <= r->heure_debut) {
        snprintf(message_erreur, taille_msg, "L'heure de fin doit etre superieure a l'heure de debut.");
        return 0;
    }
    if (r->nombre_personnes <= 0) {
        snprintf(message_erreur, taille_msg, "Le nombre de personnes doit etre positif.");
        return 0;
    }

    NoeudSalle *salle_noeud = rechercher_salle(salles, r->salle);
    if (salle_noeud == NULL) {
        snprintf(message_erreur, taille_msg, "Salle '%s' introuvable.", r->salle);
        return 0;
    }
    if (r->nombre_personnes > salle_noeud->data.capacite) {
        snprintf(message_erreur, taille_msg,
                 "Capacite insuffisante : la salle '%s' accepte max %d personnes (%d demandes).",
                 salle_noeud->data.nom, salle_noeud->data.capacite, r->nombre_personnes);
        return 0;
    }

    if (verifier_chevauchement(reservations, r->salle, r->date, r->heure_debut, r->heure_fin, r->id)) {
        snprintf(message_erreur, taille_msg,
                 "Conflit horaire : la salle '%s' est deja reservee sur ce creneau le %s.",
                 r->salle, r->date);
        return 0;
    }

    double duree = r->heure_fin - r->heure_debut;
    r->tarif = salle_noeud->data.tarif_horaire * duree;
    if (strlen(r->statut) == 0) {
        strcpy(r->statut, "CONFIRMEE");
    }
    return 1;
}

int annuler_reservation_liste(NoeudReservation *tete, int id_res, Reservation *sauvegarde) {

    NoeudReservation *courant = tete;
    while (courant != NULL) {
        if (courant->data.id == id_res) {
            if (sauvegarde) {
                *sauvegarde = courant->data;
            }
            strcpy(courant->data.statut, "ANNULEE");
            return 1;
        }
        courant = courant->suivant;
    }
    return 0;
}

int supprimer_reservation_par_id(NoeudReservation **tete, int id_res) {
    if (!tete || *tete == NULL) return 0;

    NoeudReservation *courant = *tete;
    NoeudReservation *precedent = NULL;

    while (courant != NULL) {
        if (courant->data.id == id_res) {
            if (precedent == NULL) {
                *tete = courant->suivant;
            } else {
                precedent->suivant = courant->suivant;
            }
            free(courant);
            return 1;
        }
        precedent = courant;
        courant = courant->suivant;
    }
    return 0;
}

void afficher_reservations_liste(NoeudReservation *tete) {
    printf("\n--- LISTE DES RESERVATIONS (Liste Chainee) ---\n");
    if (tete == NULL) {
        printf("Aucune reservation enregistree.\n");
        return;
    }
    NoeudReservation *courant = tete;
    while (courant != NULL) {
        double duree = courant->data.heure_fin - courant->data.heure_debut;
        printf("ID #%d | Client: %-15s | Salle: %-15s | Date: %s | %.2fh-%.2fh (%.2fh) | Pers: %2d | Tarif: %6.2f | Statut: %s\n",
               courant->data.id,
               courant->data.nom_client,
               courant->data.salle,
               courant->data.date,
               courant->data.heure_debut,
               courant->data.heure_fin,
               duree,
               courant->data.nombre_personnes,
               courant->data.tarif,
               courant->data.statut);
        courant = courant->suivant;
    }
}

void liberer_liste_reservations(NoeudReservation *tete) {
    NoeudReservation *courant = tete;
    while (courant != NULL) {
        NoeudReservation *temp = courant->suivant;
        free(courant);
        courant = temp;
    }
}
