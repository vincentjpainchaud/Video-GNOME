# Video GNOME

Video GNOME est une application de lecture vidéo pour GNOME qui combine la puissance de lecture de VLC avec l'approche de gestion de bibliothèque de Cinema.

## Fonctionnalités

- **Lecture vidéo haute performance** : Utilise GStreamer pour une lecture fluide de tous les formats vidéo courants
- **Gestion de bibliothèque** : Synchronisation automatique des vidéos depuis `~/Videos`
- **Édition des métadonnées** : Modifiez le nom et l'image de couverture de vos vidéos
- **Interface moderne** : Conçue avec GTK4 et libadwaita pour une intégration parfaite avec GNOME 44+
- **Contrôles complets** : Lecture, pause, volume, progression, plein écran

## Prérequis

- GNOME 44 ou supérieur
- GTK 4.12 ou supérieur
- libadwaita 1.4 ou supérieur
- GStreamer 1.22 ou supérieur
- Meson 1.2 ou supérieur

## Installation

### Avec GNOME Builder

1. Ouvrez GNOME Builder
2. Clonez ce dépôt ou ouvrez le dossier du projet
3. Cliquez sur le bouton "Build" (ou utilisez Ctrl+B)
4. Exécutez avec le bouton "Run" (ou F5)

### Avec Flatpak (pour le développement)

```bash
# Installer les dépendances
flatpak install org.gnome.Sdk org.gnome.Sdk.Extension.gstreamer-plugins-bad

# Builder et exécuter
flatpak-builder --user --install build-dir org.gnome.VideoGNOME.json
flatpak run org.gnome.VideoGNOME
```

### Installation système

```bash
# Configurer le projet
meson setup build --prefix=/usr/local

# Compiler
ninja -C build

# Installer
sudo ninja -C build install
```

## Structure du projet

```
.
├── src/                    # Code source
│   ├── main.c             # Point d'entrée
│   ├── window.c/h         # Fenêtre principale
│   ├── library.c/h        # Gestion de la bibliothèque
│   ├── video_player.c/h   # Lecteur vidéo
│   ├── video_item.c/h     # Élément vidéo
│   └── metadata_editor.c/h # Éditeur de métadonnées
├── data/                  # Ressources
│   ├── org.gnome.VideoGNOME.gresource.xml
│   ├── ui/               # Fichiers UI
│   └── icons/            # Icônes
├── meson.build           # Configuration Meson
├── org.gnome.VideoGNOME.json    # Manifest Flatpak
├── org.gnome.VideoGNOME.appdata.xml
└── org.gnome.VideoGNOME.desktop
```

## Utilisation

1. **Ajouter des vidéos** : Placez vos fichiers vidéo dans `~/Videos`
2. **Lire une vidéo** : Cliquez sur une vidéo dans la bibliothèque
3. **Éditer les métadonnées** : Sélectionnez une vidéo et cliquez sur le bouton d'édition
4. **Contrôles** : Utilisez les boutons de contrôle pour gérer la lecture

## Formats vidéo supportés

Tous les formats supportés par GStreamer :
- MP4, MKV, AVI, MOV, WMV, FLV, WebM, etc.

## Contribution

Les contributions sont les bienvenues ! Veuillez ouvrir une issue ou une pull request.

## Licence

Ce projet est sous licence GPL-3.0-only.

## Remerciements

- [VLC](https://flathub.org/fr/apps/org.videolan.VLC) pour l'inspiration de la performance
- [Cinema](https://flathub.org/fr/apps/com.github.artemanufrij.playmyvideos) pour l'inspiration de la gestion de bibliothèque
- [GNOME](https://www.gnome.org/) pour l'écosystème et les bibliothèques
