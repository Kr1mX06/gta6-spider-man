# Toile : Spider-Man dans GTA VI (PS5)

**English:** Toile is Krimo's Spider-Man plugin for GTA VI on a jailbroken PS5: web swinging, wall crawling and running, flips. It runs inside the CHAMPION menu. Work in progress, documentation in French.

Plugin de Krimo pour le [menu CHAMPION](https://github.com/Kr1mX06/gta6-menu-champion) : balancement, crochets sur les murs, course sur les murs, saltos.

![Vol simulé, version 8](apercus/vol_simule_v8.gif)

*Simulation calculée sur PC, pas une image du jeu.*

**Version 17** : 25/12/2026. Toujours en cours, évolution dans le [JOURNAL](JOURNAL.md). Dernier aperçu des mouvements : [apercu_plane_v17.mp4](apercus/apercu_plane_v17.mp4).

| Touche | Effet |
|---|---|
| R2 / L2 | toile de la main droite / gauche, sur le crochet affiché |
| Croix | lâcher, puis salto |
| Stick en arrière + Croix | saut arrière |
| Au mur | il grimpe ; stick bas : tenir ou descendre ; Croix : sauter |

Tant que Toile tourne, L2 et R2 ne servent qu'à elle. Coupe Toile pour retrouver tes armes.

| Dossier | Contenu |
|---|---|
| `plugin/toile.lua` | le plugin, à mettre dans `/data/krm/plugins/` |
| `plugin/anciennes/` | versions 4 à 16 (ce qui change : en tête de `toile.lua`) |
| `sources/` | partie Toile du menu : physique, fil, crochets, poses, bancs d'essai |

## Installer

Le [menu CHAMPION](https://github.com/Kr1mX06/gta6-menu-champion) version 17 ou plus contient déjà la partie Toile : rien à ajouter, il suffit du plugin et du fichier de poses. `sources/` en est la copie.
La version 8 et son correctif pour l'ancien menu restent dans l'historique de ce dépôt.

Les poses se fabriquent avec `sources/tools/toile_poses.py`, à partir du fichier de danses du menu. Ce fichier n'est pas ici.

Licence [MIT](LICENSE) sur mon travail : garde mon nom, Rim-K06510. Le reste : [CREDITS.md](CREDITS.md)
