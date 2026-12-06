# Système de Gestion de Réservations (Langage C)

Projet complet en langage C couvrant les 6 tâches demandées et mettant en œuvre :
- **Listes chaînées** (`src/liste_chainee.c`) : stockage dynamique des salles et réservations, détection des chevauchements, vérification de capacité, calcul du tarif, statistiques.
- **File (FIFO)** (`src/file_attente.c`) : file d'attente des demandes de réservation (Premier Entré, Premier Sorti).
- **Pile (LIFO)** (`src/pile_historique.c`) : historique des actions et annulation (`UNDO`) de la dernière modification (Dernier Entré, Premier Sorti).
- **Persistance & Facturation** (`src/persistance_factures.c`) : sauvegarde/chargement des tarifs (`config_tarifs.txt`), sauvegarde automatique des réservations (`reservations_data.txt`), génération de factures dans `factures/`.

## Compilation et exécution sur votre PC

### Sous Linux / macOS
```bash
make
./gestion_reservations
```
*(Ou directement avec `gcc` :)*
```bash
gcc -Wall -Wextra -std=c11 -Iinclude src/*.c -o gestion_reservations
./gestion_reservations
```

### Sous Windows (avec MinGW / GCC)
```bat
gcc -Wall -Wextra -std=c11 -Iinclude src\*.c -o gestion_reservations.exe
gestion_reservations.exe
```
