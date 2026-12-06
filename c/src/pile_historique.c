#include "../include/structures.h"

void initialiser_pile(PileHistorique *p) {
    p->sommet = NULL;
    p->taille = 0;
}

int pile_est_vide(const PileHistorique *p) {
    return (p->sommet == NULL);
}

void empiler_action(PileHistorique *p, TypeAction type, Reservation res) {
    NoeudPile *nouveau = (NoeudPile*)malloc(sizeof(NoeudPile));
    if (!nouveau) {
        fprintf(stderr, "Erreur d'allocation memoire pour la pile d'historique.\n");
        return;
    }
    nouveau->type = type;
    nouveau->reservation_avant = res;
    nouveau->suivant = p->sommet;
    p->sommet = nouveau;
    p->taille++;
}

int depiler_action(PileHistorique *p, TypeAction *type_out, Reservation *res_out) {
    if (pile_est_vide(p)) {
        return 0;
    }
    NoeudPile *temp = p->sommet;
    if (type_out) *type_out = temp->type;
    if (res_out) *res_out = temp->reservation_avant;
    p->sommet = temp->suivant;
    free(temp);
    p->taille--;
    return 1;
}

void afficher_pile_historique(const PileHistorique *p) {
    printf("\n--- PILE D'HISTORIQUE / UNDO (LIFO - %d action(s)) ---\n", p->taille);
    if (pile_est_vide(p)) {
        printf("Aucune action dans la pile d'historique.\n");
        return;
    }
    NoeudPile *courant = p->sommet;
    int niveau = 1;
    while (courant != NULL) {
        const char *libelle = (courant->type == ACTION_AJOUT_RESERVATION)
                             ? "AJOUT RESERVATION"
                             : "ANNULATION RESERVATION";
        printf("[Sommet -%d (LIFO)] %s | ID #%d | Client: %s | Salle: %s\n",
               niveau++,
               libelle,
               courant->reservation_avant.id,
               courant->reservation_avant.nom_client,
               courant->reservation_avant.salle);
        courant = courant->suivant;
    }
}

void liberer_pile(PileHistorique *p) {
    TypeAction t;
    Reservation r;
    while (!pile_est_vide(p)) {
        depiler_action(p, &t, &r);
    }
}
