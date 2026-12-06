#include "../include/structures.h"

void initialiser_file(FileDemandes *f) {
    f->tete = NULL;
    f->queue = NULL;
    f->taille = 0;
}

int file_est_vide(const FileDemandes *f) {
    return (f->tete == NULL);
}

void enfiler_demande(FileDemandes *f, Reservation r) {
    NoeudFile *nouveau = (NoeudFile*)malloc(sizeof(NoeudFile));
    if (!nouveau) {
        fprintf(stderr, "Erreur d'allocation memoire pour la file d'attente.\n");
        return;
    }
    strcpy(r.statut, "EN_ATTENTE");
    nouveau->demande = r;
    nouveau->suivant = NULL;

    if (f->queue == NULL) {

        f->tete = nouveau;
        f->queue = nouveau;
    } else {

        f->queue->suivant = nouveau;
        f->queue = nouveau;
    }
    f->taille++;
}

int defiler_demande(FileDemandes *f, Reservation *r_sortie) {
    if (file_est_vide(f)) {
        return 0;
    }
    NoeudFile *temp = f->tete;
    if (r_sortie) {
        *r_sortie = temp->demande;
    }
    f->tete = f->tete->suivant;
    if (f->tete == NULL) {
        f->queue = NULL;
    }
    free(temp);
    f->taille--;
    return 1;
}

void afficher_file_demandes(const FileDemandes *f) {
    printf("\n--- FILE D'ATTENTE DES DEMANDES (FIFO - %d element(s)) ---\n", f->taille);
    if (file_est_vide(f)) {
        printf("La file d'attente est vide.\n");
        return;
    }
    NoeudFile *courant = f->tete;
    int pos = 1;
    while (courant != NULL) {
        printf("[Pos %d - FIFO] Client: %-15s | Salle: %-15s | Date: %s | %.2fh-%.2fh | Pers: %d\n",
               pos++,
               courant->demande.nom_client,
               courant->demande.salle,
               courant->demande.date,
               courant->demande.heure_debut,
               courant->demande.heure_fin,
               courant->demande.nombre_personnes);
        courant = courant->suivant;
    }
}

void liberer_file(FileDemandes *f) {
    Reservation dummy;
    while (!file_est_vide(f)) {
        defiler_demande(f, &dummy);
    }
}
