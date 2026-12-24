# Toile : Spider-Man dans GTA VI (PS5)

Plugin de Krimo pour le [menu CHAMPION](https://github.com/Kr1mX06/gta6-menu-champion) : balancement, crochets sur les murs, saltos.

![Vol simulé, version 8](apercus/vol_simule_v8.gif)

*Simulation calculée sur PC, pas une image du jeu.*

**Version 8** : installée et essayée en jeu par Krimo le 24/12/2026. La version 9 est en cours et n'est pas encore ici.

| Touche | Effet |
|---|---|
| R2, sans arme | lance une toile sur le crochet affiché |
| Croix | lâcher, puis salto |
| Stick en arrière + Croix | saut arrière |

| Dossier | Contenu |
|---|---|
| `plugin/toile.lua` | le plugin, à mettre dans `/data/krm/plugins/` |
| `plugin/anciennes/` | versions 4 à 7 |
| `sources/` | fichiers ajoutés au menu : physique, crochets, poses, bancs d'essai |
| `menu-toile-v8.patch` | changements dans les fichiers du menu |

## Ajouter Toile au menu

Avec les trois dépôts côte à côte, dans Git Bash :

```sh
cd gta6-menu-champion
patch --binary -p1 -d krm-menu < ../gta6-vehicules/menu/vraies.patch
cp -r ../gta6-spider-man/sources/. krm-menu/
git apply ../gta6-spider-man/menu-toile-v8.patch
```

Puis compiler le menu (voir son README). Vérifié : redonne la version posée sur la PS5 (`a9372772`), au numéro de compilation près.

Les 14 poses se fabriquent avec `sources/tools/toile_poses.py`, à partir du fichier de danses du menu. Ce fichier n'est pas ici.

Auteurs : [CREDITS.md](CREDITS.md)
