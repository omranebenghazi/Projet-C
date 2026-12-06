# Connexion du site à Google Sheets

Le site utilise Google Apps Script comme passerelle entre `index.html` et Google Sheets. Le navigateur ne peut pas écrire directement dans une feuille Google.

## 1. Créer la feuille

1. Créez une nouvelle feuille sur [Google Sheets](https://sheets.google.com/).
2. Donnez-lui un nom, par exemple `Reservations salles`.
3. Dans cette feuille, ouvrez **Extensions → Apps Script**.

## 2. Installer le script

1. Ouvrez le fichier `google-apps-script/Code.gs` fourni dans ce projet.
2. Copiez tout son contenu dans l'éditeur Apps Script (fichier `Code.gs`).
3. Enregistrez le projet.

## 3. Déployer l'application Web

1. Cliquez sur **Déployer → Nouveau déploiement**.
2. Choisissez le type **Application Web**.
3. Dans « Exécuter en tant que », choisissez **Moi**.
4. Dans « Qui a accès », choisissez **Tout le monde** pour permettre au site statique d'accéder à la feuille sans connexion Google sur chaque PC.
5. Cliquez sur **Déployer**, autorisez les accès demandés et copiez l'URL de l'application Web qui se termine par `/exec`.

> Attention : avec le réglage « Tout le monde », toute personne qui possède l'URL de l'application Web peut potentiellement lire ou modifier les données de cette feuille. Utilisez ce montage pour un projet de démonstration et évitez d'y stocker des données personnelles ou confidentielles.

## 4. Coller l'URL dans le site

Dans `js/app.js`, repérez cette ligne au début du fichier :

```js
const API_URL='COLLER_ICI_URL_WEB_APP_GOOGLE_APPS_SCRIPT';
```

Remplacez le texte entre apostrophes par l'URL `/exec` copiée à l'étape précédente, par exemple :

```js
const API_URL='https://script.google.com/macros/s/VOTRE_ID_DE_DEPLOIEMENT/exec';
```

Ne modifiez pas les apostrophes.

## 5. Publier et tester

1. Enregistrez `js/app.js`.
2. Publiez à nouveau le dossier complet du site sur Netlify (ou votre hébergeur), en conservant les dossiers `css`, `js` et `google-apps-script`.
3. Ouvrez le site et vérifiez que le message sous le menu indique « Connecté à Google Sheets ».
4. Ajoutez une réservation depuis le premier PC.
5. Ouvrez la même adresse du site sur un deuxième PC : les données se mettent à jour automatiquement, avec une vérification environ toutes les 7 secondes.

Au premier démarrage sur une feuille vide, le site initialise la feuille avec les données locales déjà présentes sur le premier navigateur (ou avec les données de démonstration si aucune sauvegarde locale n'existe).

## Notes

- Les réservations, les salles, la file d'attente et l'historique sont enregistrés dans Google Sheets sous forme d'un document JSON dans la feuille `Donnees`.
- Le navigateur conserve aussi une copie locale de secours.
- Pour un petit projet ou une démonstration, cette version convient. Comme elle enregistre l'état complet en un seul document, évitez les modifications simultanées sur plusieurs ordinateurs au même instant : la dernière sauvegarde peut remplacer une modification concurrente.
- Si vous modifiez le code Apps Script après le déploiement, créez une nouvelle version via **Déployer → Gérer les déploiements → Modifier → Nouvelle version**.
