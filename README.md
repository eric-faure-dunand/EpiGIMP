# EpiGIMP

Éditeur graphique raster minimaliste, inspiré de GIMP, écrit en C++20 avec OpenGL et Dear ImGui.
Projet Epitech (professional work).

On ouvre une image, on peint dessus sur plusieurs calques, on applique des filtres, puis on exporte le résultat.

## Fonctionnalités

**Image**
- Ouverture d'une image passée en argument (PNG, JPG, BMP, TGA, GIF, PSD, HDR, PNM — tout ce que lit `stb_image`) : le champ Export prend son chemin, exporter écrase donc l'image d'origine (on peut changer le chemin avant)
- Sans argument : projet vierge de 600 × 800 px (largeur × hauteur) sur fond blanc, enregistré par défaut sous `untitledProject.png`
- Menu *Fichier* (sélecteur de fichiers natif du système) :
  - **Nouveau** : propose de sauvegarder le projet actuel (au chemin du champ Export), puis ouvre un projet vierge
  - **Nouveau depuis un fichier** : comme *Nouveau*, mais le projet part de l'image choisie (le champ Export prend son chemin)
  - **Importer** : ajoute l'image choisie comme nouveau calque, collée en haut à gauche (rognée si elle est plus grande que le document)
- Menu *Sélection* : **Tout sélectionner** (`Ctrl+A`) et **Désélectionner** (`Ctrl+Shift+A`)
- Export de l'image composée en **PNG**, **BMP** ou **JPG** (qualité 90), le format est déduit de l'extension
- À la fermeture de la fenêtre, propose toujours de sauvegarder le projet (au chemin du champ Export) : *Oui*, *Non* ou *Annuler*. Si la sauvegarde échoue, la fenêtre reste ouverte et l'erreur s'affiche dans la barre d'état
- Zoom de 12,5 % à 800 %, en bas à droite de la barre d'état comme dans Paint (boutons − / + par paliers et curseur) : les pixels restent nets et la vue reste centrée

**Calques**
- Ajout / suppression de calques (le dernier calque ne peut pas être supprimé)
- Visibilité par calque, sélection du calque actif
- Déplacement des calques par glisser-déposer dans le panneau : un calque lâché sur un autre prend sa place (Annuler / Rétablir suivent le calque déplacé). Le fond (calque du bas) ne se déplace pas et aucun calque ne peut passer en dessous
- Composition alpha de tous les calques visibles, du bas vers le haut
- **Masque de calque** en niveaux de gris : blanc = visible, noir = caché

**Outils**

| Outil | Raccourci | Effet |
|---|---|---|
| Pinceau | `P` | Peint avec la couleur courante. En mode masque : rend la zone visible |
| Stabilo | `H` | Peint en parallélogramme (largeur 2× la taille, hauteur = la taille). En mode masque : rend la zone visible |
| Crayon | `C` | Peint en laissant des pixels non peints (grain fixe, densité réglée par le curseur *Grain*). En mode masque : rend la zone visible |
| Gomme | `Shift+E` | Rend les pixels transparents. En mode masque : cache la zone |
| Seau | `Shift+B` | Remplit avec la couleur courante la zone autour du clic dont la couleur est proche de celle du pixel cliqué (calque actif, sans sortir de la sélection). Curseur *Tolérance* : 0 % = uniquement la même couleur, 100 % = tout. En mode masque : rend la zone visible |
| Formes | `U` | Un clic sur le bouton ouvre le menu des formes (ligne, rond, rectangle, triangle, pentagone, hexagone, flèche, étoile, cœur). Maintenir le clic sur l'image : la forme s'agrandit du point de départ jusqu'au curseur, comme dans Paint (la ligne va du point de départ au curseur, les autres formes remplissent le rectangle entre les deux), et se fige au relâchement. Contour seul, en trait plein, dont l'épaisseur suit le curseur *Taille*. En mode masque : rend le contour visible |
| Pipette | `O` | Reprend la couleur et l'alpha de l'image sous le curseur |
| Sélection rectangulaire | `R` | Limite le pinceau et la gomme à l'intérieur du rectangle, tracé en pointillé noir et blanc pour rester visible sur tous les fonds. Ses huit poignées (coins et milieux des bords) l'agrandissent ou la réduisent sans la refaire, et le curseur change sur les poignées et à l'intérieur pour montrer l'action possible. Une sélection de moins de 5 × 5 px est retirée au relâchement (un simple clic désélectionne). Dessiner en dehors du rectangle affiche « hors du cadre » en rouge dans la barre d'état. Glisser depuis l'intérieur du rectangle déplace ses pixels sur le calque actif, comme dans Paint : la zone vidée devient blanche sur le calque du bas et transparente sur les autres, et les pixels sont posés au relâchement (ils remplacent ce qu'ils recouvrent). En mode masque : déplace le masque, la zone vidée redevient visible |

Chaque bouton de la barre d'outils affiche une infobulle avec son nom, son raccourci et ce qu'il fait.

La barre d'outils n'affiche que les réglages utilisés par l'outil actif (*Taille*, *Grain* pour le crayon, *Tolérance* pour le seau). Si la fenêtre est trop étroite, une barre de défilement horizontale apparaît sous la barre d'outils (aussi Maj + molette).

Sous le sélecteur RGB, la barre *Alpha* (fond en damier) règle l'opacité de la couleur de 0 (transparent) à 1 (opaque). Le pinceau, le stabilo, le crayon, le seau et les formes écrivent cet alpha tel quel dans le calque, sans le mélanger avec ce qui y est déjà peint. Sans effet en mode masque.

**Filtres** (menu *Filtres*, appliqués au calque actif entier)
- Niveaux de gris
- Inversion des couleurs
- Luminosité / Contraste (de -100 à +100)
- Vibrance / Saturation / Teinte : vibrance et saturation de -100 % à +100 % (la vibrance renforce surtout les couleurs ternes, -100 % de saturation donne du gris), teinte de -180° à +180°

**Historique**
- Annuler / Rétablir sur **un seul niveau** (dernier coup de pinceau ou dernier filtre)

### Raccourcis clavier

| Action | Raccourci |
|---|---|
| Pinceau / Stabilo / Crayon / Gomme / Seau / Formes / Pipette / Sélection | `P` / `H` / `C` / `Shift+E` / `Shift+B` / `U` / `O` / `R` |
| Annuler | `Ctrl+Z` |
| Rétablir | `Ctrl+Y` |
| Tout sélectionner | `Ctrl+A` |
| Désélectionner | `Ctrl+Shift+A` |
| Taille du pinceau − / + | `[` / `]` ou `-` / `+` du pavé numérique |

Les raccourcis sont désactivés pendant la saisie dans un champ texte (ex. chemin d'export).

## Prérequis

- CMake ≥ 3.16
- Un compilateur C++20 (g++ ou clang++ récent)
- `git` (CMake télécharge GLFW au premier build)
- Les headers OpenGL et ceux nécessaires à GLFW (X11 et Wayland)
- GTK3 (sélecteur de fichiers natif sous Linux)

Sous Debian / Ubuntu :

```bash
sudo apt install build-essential cmake git \
    libgl-dev libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev \
    libwayland-dev libxkbcommon-dev wayland-protocols libgtk-3-dev
```

## Build

```bash
mkdir -p build && cd build
cmake ..
cmake --build . -j
```

L'exécutable `EpiGIMP` est généré **à la racine du dépôt** (pas dans `build/`).
Le projet compile avec `-Wall -Wextra -Werror` : tout warning casse le build.

## Lancer

```bash
./EpiGIMP                            # projet vierge 600 × 800, fond blanc
./EpiGIMP chemin/vers/une/image.png  # projet ouvert depuis une image
```

| Code de retour | Signification |
|---|---|
| `0` | Fermeture normale |
| `2` | Fichier d'entrée introuvable ou illisible comme image |
| `84` | Erreur (échec GLFW / OpenGL / sélecteur de fichiers…) |

Le chemin d'export saisi dans l'interface est relatif au dossier depuis lequel on lance le programme.
Les icônes sont chargées depuis `assets/` via un chemin absolu fixé à la compilation, le programme peut donc être lancé depuis n'importe où.

## Dépendances

Toutes les dépendances sont fournies avec le dépôt ou récupérées automatiquement, il n'y a rien à installer à la main.

| Lib | Emplacement | Origine |
|---|---|---|
| GLFW 3.4 | téléchargée par CMake (`FetchContent`) | https://github.com/glfw/glfw |
| glad (OpenGL 3.3 Core) | `vendor/glad/` | généré depuis https://gen.glad.sh (C, API `gl`, 3.3 Core) |
| Dear ImGui 1.92.9 | `vendor/imgui/` | https://github.com/ocornut/imgui (avec `backends/`) |
| stb_image / stb_image_write | `vendor/stb/` | https://github.com/nothings/stb |
| nativefiledialog-extended 1.4.1 | téléchargée par CMake (`FetchContent`) | https://github.com/btzy/nativefiledialog-extended |

Les icônes de `assets/icons/` viennent de GIMP (CC BY-SA 4.0) et de Material Icons (Apache 2.0), voir [assets/CREDITS.md](assets/CREDITS.md).

## Architecture

```
main ──► Core ──► UI ─────────► Document ──► Layer (buffer RGBA + masque)
                  │               │
                  │               └─► Composite() ──► Canvas (texture OpenGL)
                  ├─► Filter    (filtres appliqués sur un Layer)
                  ├─► Tool      (description des outils : icône, nom, raccourci)
                  ├─► Widgets   (boutons-icônes, infobulles)
                  └─► IconLibrary ──► Icon (PNG → texture OpenGL)
```

| Module | Rôle |
|---|---|
| `Core` | Point d'entrée applicatif, boucle principale |
| `UI` | Fenêtre GLFW, contexte ImGui, entrées souris/clavier, panneaux (outils, calques, export, menu) |
| `Document` | Liste ordonnée des calques, calque actif, composition, chargement / export |
| `Layer` | Buffer RGBA, masque 8 bits, dessin au pinceau avec découpe optionnelle par sélection |
| `Canvas` | Texture OpenGL affichant le résultat composé |
| `Filter` | Niveaux de gris, inversion, luminosité / contraste, vibrance / saturation / teinte |
| `Tool` | Table des outils : ajouter un outil = ajouter une entrée |
| `Widgets` | Widgets ImGui réutilisables (`IconButton`, `RichTooltip`, `Hint`) |
| `Icon` | Chargement d'icônes PNG en texture, recolorables à l'affichage |
| `Error` / `Printer` | Exceptions du projet (`Error`, `FileNotFound`, `Warning`) et affichage coloré |

## Structure du dépôt

```
.
├── CMakeLists.txt
├── assets/
│   ├── CREDITS.md       # sources et licences des icônes
│   └── icons/
├── project/
│   ├── include/         # headers, un sous-dossier par module
│   └── src/             # sources, même arborescence que include/
└── vendor/              # glad, imgui, stb
```

## Contribuer

- Une branche par issue GitHub, nommée `<numéro>-<titre-de-l-issue>` (ex. `45-upgrade-ui-ux-tools-bar`)
- Merge dans `main` via Pull Request
- Le build doit passer sans warning avant de merger
