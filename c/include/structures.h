#ifndef STRUCTURES_H
#define STRUCTURES_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_STR 100
#define MAX_EQUIP 200
#define FICHIER_TARIFS "config_tarifs.txt"
#define FICHIER_RESERVATIONS "reservations_data.txt"
#define DOSSIER_FACTURES "factures"

typedef struct {
    char nom[MAX_STR];
    int capacite;
    double tarif_horaire;
    char equipements[MAX_EQUIP];
} Salle;

typedef struct {
    int id;
    char nom_client[MAX_STR];
    char salle[MAX_STR];
    char date[16];
    double heure_debut;
    double heure_fin;
    int nombre_personnes;
    double tarif;
    char statut[24];
} Reservation;

typedef struct {
    int id_reservation;
    char client[MAX_STR];
    char salle[MAX_STR];
    char date[16];
    double duree;
    double montant;
} Facture;

typedef struct NoeudSalle {
    Salle data;
    struct NoeudSalle *suivant;
} NoeudSalle;

typedef struct NoeudReservation {
    Reservation data;
    struct NoeudReservation *suivant;
} NoeudReservation;

typedef struct NoeudFile {
    Reservation demande;
    struct NoeudFile *suivant;
} NoeudFile;

typedef struct {
    NoeudFile *tete;
    NoeudFile *queue;
    int taille;
} FileDemandes;

typedef enum {
    ACTION_AJOUT_RESERVATION = 1,
    ACTION_ANNULATION_RESERVATION = 2
} TypeAction;

typedef struct NoeudPile {
    TypeAction type;
    Reservation reservation_avant;
    struct NoeudPile *suivant;
} NoeudPile;

typedef struct {
    NoeudPile *sommet;
    int taille;
} PileHistorique;

NoeudSalle* ajouter_salle_liste(NoeudSalle *tete, Salle s);
NoeudSalle* rechercher_salle(NoeudSalle *tete, const char *nom_salle);
void afficher_salles_liste(NoeudSalle *tete);
void liberer_liste_salles(NoeudSalle *tete);

NoeudReservation* ajouter_reservation_liste(NoeudReservation *tete, Reservation r);
int verifier_chevauchement(NoeudReservation *tete, const char *salle, const char *date,
                          double debut, double fin, int ignore_id);
int valider_et_calculer_reservation(NoeudSalle *salles, NoeudReservation *reservations,
                                    Reservation *r, char *message_erreur, size_t taille_msg);
int annuler_reservation_liste(NoeudReservation *tete, int id_res, Reservation *sauvegarde);
int supprimer_reservation_par_id(NoeudReservation **tete, int id_res);
void afficher_reservations_liste(NoeudReservation *tete);
void liberer_liste_reservations(NoeudReservation *tete);
int generer_prochain_id(NoeudReservation *tete);

void initialiser_file(FileDemandes *f);
int file_est_vide(const FileDemandes *f);
void enfiler_demande(FileDemandes *f, Reservation r);
int defiler_demande(FileDemandes *f, Reservation *r_sortie);
void afficher_file_demandes(const FileDemandes *f);
void liberer_file(FileDemandes *f);

void initialiser_pile(PileHistorique *p);
int pile_est_vide(const PileHistorique *p);
void empiler_action(PileHistorique *p, TypeAction type, Reservation res);
int depiler_action(PileHistorique *p, TypeAction *type_out, Reservation *res_out);
void afficher_pile_historique(const PileHistorique *p);
void liberer_pile(PileHistorique *p);

void mettre_a_jour_tarif_salle(NoeudSalle *salles, const char *nom_salle, double nouveau_tarif);
void sauvegarder_tarifs_config(NoeudSalle *salles, const char *chemin_fichier);
NoeudSalle* charger_tarifs_config(NoeudSalle *tete_salles, const char *chemin_fichier);

int generer_facture_reservation(const Reservation *r, const char *dossier);

void afficher_statistiques(NoeudSalle *salles, NoeudReservation *reservations);

void sauvegarder_reservations_fichier(NoeudReservation *tete, const char *chemin_fichier);
NoeudReservation* charger_reservations_fichier(const char *chemin_fichier);

#endif
