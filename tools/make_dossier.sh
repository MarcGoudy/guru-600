#!/bin/zsh
# Après une modification : met à jour l'app Guru-600, le zip, le site, le dossier de diffusion Guru-600 et sa copie sur 1To.
#   p600/make_dossier.sh        (le firmware doit être compilé : Felucca/build/felucca.fwsc)
set -e
F=~/Documents/FM-1; A=/Applications/Guru-600.app; R=$A/Contents/Resources; G=$F/Guru-600
FW=$F/Felucca/build/felucca.fwsc
V=$(sed -n 's/^#define GURU_VERSION "\(.*\)".*/\1/p' $F/Felucca/firmware/src/guru_version.h)   # (la version : le seul endroit)
sed -i '' -E "s/\?v=[0-9.]+\"/?v=$V\"/g" $F/p600/editeur/index.html   # (17/11 : les fichiers de l'éditeur marqués de la version : un navigateur ne garde pas l'ancien)
export GURU_VERSION=$V   # (21/11/2026 : lue par l'émulateur pour sa fenêtre « À propos », Mac et Windows)
# 1. l'app : firmware, notice
pkill -f "Guru-600.app/Contents/" || true
# l'émulateur (avec sa façade) est l'exécutable même de l'app : sans lanceur en shell, « Ouvrir quand même » le couvre
(cd $F/fm1-emu-src && cargo build --release -p fm1-live 2>&1 | tail -1)
# 17/11/2026 : aussi pour les Mac Intel, depuis macOS 10.13 (rustup a la cible x86_64 ; le cargo de Homebrew ne l'a pas)
T=~/.rustup/toolchains/stable-aarch64-apple-darwin/bin
(cd $F/fm1-emu-src && PATH="$T:$PATH" RUSTC=$T/rustc MACOSX_DEPLOYMENT_TARGET=10.13 $T/cargo build --release -p fm1-live --target x86_64-apple-darwin 2>&1 | tail -1)
lipo -create $F/fm1-emu-src/target/release/fm1-live $F/fm1-emu-src/target/x86_64-apple-darwin/release/fm1-live -output $A/Contents/MacOS/Guru-600; rm -f $R/Guru-600
/usr/libexec/PlistBuddy -c "Set :LSMinimumSystemVersion 10.13" $A/Contents/Info.plist 2>/dev/null || /usr/libexec/PlistBuddy -c "Add :LSMinimumSystemVersion string 10.13" $A/Contents/Info.plist
cp $FW $F/Firmwares/guru-600.fwsc; cp $FW $F/Partage/guru-600.fwsc; cp $FW $R/guru-600.fwsc
rm -rf $R/Notice; mkdir -p $R/Notice; (cd $F/p600/notice && cp index.html $R/Notice/ && cp -R img shots fonts $R/Notice/)
/usr/libexec/PlistBuddy -c "Set :CFBundleShortVersionString $V" -c "Set :CFBundleVersion $V" $A/Contents/Info.plist   # (la version de l'app = celle du firmware)
cp $F/p600/icone/v2/emulator.icns $R/applet.icns   # (16/11/2026 : l'icône EMULATOR de Marc)
codesign --force --deep -s - $A 2>&1 | tail -1
rm -f $F/Partage/Guru-600.zip; ditto -c -k --keepParent $A $F/Partage/Guru-600.zip
# l'installateur Mac (image disque) : le visiteur passe par lui, l'application téléchargée par le navigateur serait bloquée
zsh $F/p600/mac/make_dmg.sh https://guru-600.com/telecharger/Guru-600-Mac.zip $F/Partage > /dev/null
# 2. le site
# (1.7.0, 8/12/2026) avec la passerelle 1.6.1 et l'installateur de m-bootloader : la page enchaîne les étapes pour un FM-1 plus ancien
~/.venvs/guru-build/bin/python $F/p600/site/make_site_guru.py $FW $F/Partage/site-installation $F/Felucca/build/guru-600-1.6.1.fwsc $F/Firmwares/fm1-uboot.fwsc
# 3. le dossier de diffusion
mkdir -p "$G/1 Firmware" "$G/2 Application Mac" "$G/3 Notice/Notice HTML" "$G/4 Site web" "$G/5 Sources" "$G/6 Licences" "$G/7 Éditeur"
rm -f "$G/1 Firmware/"guru-600-*.fwsc; cp $FW "$G/1 Firmware/guru-600-$V.fwsc"
rm -rf "$G/2 Application Mac/Guru-600.app"; ditto $A "$G/2 Application Mac/Guru-600.app"; cp $F/Partage/Guru-600.zip "$G/2 Application Mac/Guru-600-Mac.zip"; cp $F/Partage/Guru-600-Installer-Mac.dmg "$G/2 Application Mac/"
# l'application Windows, refaite ici (après l'application Mac, à laquelle make_windows.sh compare son firmware)
zsh $F/p600/windows/make_windows.sh > /dev/null
rm -rf "$G/2 Application Windows"; mkdir -p "$G/2 Application Windows"
ditto $F/p600/windows/build/Guru-600 "$G/2 Application Windows/Guru-600"; cp $F/Partage/Guru-600-Windows.zip "$G/2 Application Windows/"
cmp $FW "$G/2 Application Windows/Guru-600/guru-600.fwsc" || { echo "application Windows : firmware périmé (relancer p600/windows/make_windows.sh)"; exit 1; }
# (5/12/2026, 1.6.0) Screen fait partie de l'application Guru-600 (mode Screen) : plus d'application Guru-600 Screen à part
rm -rf "$G/2 Application Mac/Guru-600 Screen.app" "$G/2 Application Mac/Guru-600-Screen-Mac.zip" "$G/2 Application Mac/Guru-600-Screen-Installer-Mac.dmg"
cp $F/Partage/"Guru-600 - User guide - Notice.pdf" "$G/3 Notice/"
rm -rf "$G/3 Notice/Notice HTML"; mkdir -p "$G/3 Notice/Notice HTML"; (cd $F/p600/notice && cp index.html "$G/3 Notice/Notice HTML/" && cp -R img shots fonts "$G/3 Notice/Notice HTML/")
rm -rf "$G/4 Site web"; ditto $F/Partage/site-installation "$G/4 Site web"
# l'éditeur web et son guide, côte à côte (son « ? » ouvre ../guide/), comme sur le site, avec le PDF du guide
E="$G/7 Éditeur/Guru-600 Editor"; rm -rf "$G/7 Éditeur"; mkdir -p "$E"
ditto $F/Partage/site-installation/editor "$E/editor"; ditto $F/Partage/site-installation/guide "$E/guide"
cp $F/Partage/"Guru-600 Editor - Guide.pdf" "$E/"
(cd "$G/7 Éditeur" && ditto -c -k --keepParent "Guru-600 Editor" "Guru-600-Editor.zip")
# (16/11/2026, Marc) l'application Guru-600 Editor, hors ligne, avec son icône : Mac (application + son installateur) et Windows (lanceur + éditeur)
zsh $F/p600/mac/editor/make_editor_app.sh > /dev/null; zsh $F/p600/mac/editor/make_editor_dmg.sh > /dev/null 2>&1; zsh $F/p600/windows/editor/make_editor_windows.sh > /dev/null
cp $F/Partage/Guru-600-Editor-Installer-Mac.dmg $F/Partage/Guru-600-Editor-Mac.zip $F/Partage/Guru-600-Editor-Windows.zip "$G/7 Éditeur/"
T=$(mktemp -d)
(cd $F/Felucca && git diff > "$G/5 Sources/guru-600-vs-felucca-63f88ec.patch" && mkdir -p $T/guru-600-firmware &&
 { git ls-files -co --exclude-standard | grep -v '^build/'; } | while read f; do [ -f "$f" ] && mkdir -p "$T/guru-600-firmware/$(dirname "$f")" && cp "$f" "$T/guru-600-firmware/$f"; done)
(cd $F/Felucca/firmware/engines && git ls-files | while read f; do mkdir -p "$T/guru-600-firmware/firmware/engines/$(dirname "$f")"; cp "$f" "$T/guru-600-firmware/firmware/engines/$f"; done)
mkdir -p $T/guru-600-tools; rsync -a --exclude 'build/' --exclude 'dbg/' --exclude 'wav*/' --exclude 'manuels/' --exclude 'American Uncial*' --exclude '*.wav' --exclude 'splash/' --exclude '__pycache__' --exclude 'windows/build/' --exclude '*.o' --exclude 'target/' $F/p600/ $T/guru-600-tools/
(cd $F/fm1-emu-src && git diff > "$G/5 Sources/fm1-emu-guru-600.patch" && mkdir -p $T/fm1-emu-guru-600 && git ls-files -co --exclude-standard | grep -v '^target/' | while read f; do mkdir -p "$T/fm1-emu-guru-600/$(dirname "$f")"; cp "$f" "$T/fm1-emu-guru-600/$f"; done)
rm -f "$G/5 Sources/"*.zip
(cd $T && zip -qr "$G/5 Sources/guru-600-firmware-source.zip" guru-600-firmware && zip -qr "$G/5 Sources/guru-600-tools-source.zip" guru-600-tools && zip -qr "$G/5 Sources/fm1-emu-guru-600-source.zip" fm1-emu-guru-600)
rm -rf $T
# 4. la copie sur 1To, puis la vérification
if [ -z "$NO_1TO" ] && [ -d /Volumes/1To ]; then   # (NO_1TO=1 : la copie sur le 1To lancée à part)
  # (8, 9, 10 : seulement sur le 1To — firmwares officiels, annonces, sauvegardes du FM-1 — jamais effacés)
  # (15/11 : seuls les dossiers 1 à 7 et les fichiers de tête ; sans aucune suppression. Un
  #  « --delete » sur tout /Volumes/1To/Guru-600 a effacé « 11 Site guru-600.com », qui n'existe que sur le 1To)
  #  Règle de Marc (15/11) : INTERDICTION de supprimer quoi que ce soit sur le 1To ; copies sans --delete, sans rm.
  for d in "1 Firmware" "2 Application Mac" "2 Application Windows" "3 Notice" "4 Site web" "5 Sources" "6 Licences" "7 Éditeur"; do
    [ -d "$G/$d" ] && mkdir -p "/Volumes/1To/Guru-600/$d" && rsync -a "$G/$d/" "/Volumes/1To/Guru-600/$d/"
  done
  for f in "$G"/*(.N); do cp "$f" /Volumes/1To/Guru-600/; done
  ok=1; for d in "1 Firmware" "2 Application Mac" "2 Application Windows" "3 Notice" "4 Site web" "5 Sources" "6 Licences" "7 Éditeur"; do
    [ -d "$G/$d" ] && { diff -rq "$G/$d" "/Volumes/1To/Guru-600/$d" > /dev/null || ok=0; }
  done; [ $ok = 1 ] && echo "1To : copie identique (dossiers 1 à 7)"
else
  echo "1To non monté : copie à refaire"
fi
cmp -s $FW "$G/1 Firmware/guru-600-$V.fwsc" && cmp -s $FW "$G/4 Site web/firmware/guru-600-$V.fwsc" && cmp -s $FW $R/guru-600.fwsc && echo "firmware identique partout"
