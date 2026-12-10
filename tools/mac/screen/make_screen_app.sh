#!/bin/zsh
# Guru-600 Screen pour Mac (5/12/2026, Marc) : l'écran du vrai FM-1 en grand sur l'ordinateur, et sa façade jouée depuis
# lui (fm1-emu-src/crates/fm1-live/src/bin/guru-screen.rs ; le firmware : Felucca/firmware/src/screen_mirror.c).
# Une application universelle (Apple silicon et Intel, macOS 10.13 et plus), signée ad hoc, dans build/.
#   zsh p600/mac/screen/make_screen_app.sh
set -e
F=~/Documents/FM-1; H=${0:A:h}; A="$H/build/Guru-600 Screen.app"
V=$(sed -n 's/^#define GURU_VERSION "\(.*\)".*/\1/p' $F/Felucca/firmware/src/guru_version.h)
(cd $F/fm1-emu-src && cargo build --release -p fm1-live --bin guru-screen 2>&1 | tail -1)
T=~/.rustup/toolchains/stable-aarch64-apple-darwin/bin
(cd $F/fm1-emu-src && PATH="$T:$PATH" RUSTC=$T/rustc MACOSX_DEPLOYMENT_TARGET=10.13 $T/cargo build --release -p fm1-live --bin guru-screen --target x86_64-apple-darwin 2>&1 | tail -1)
rm -rf "$A"; mkdir -p "$A/Contents/MacOS" "$A/Contents/Resources"
lipo -create $F/fm1-emu-src/target/release/guru-screen $F/fm1-emu-src/target/x86_64-apple-darwin/release/guru-screen -output "$A/Contents/MacOS/Guru-600 Screen"
cp $F/p600/icone/v2/screen.icns "$A/Contents/Resources/applet.icns"   # (l icône SCREEN : make_screen_icon.py ; le Dock prend la couleur du FM-1)
cat > "$A/Contents/Info.plist" <<PL
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict>
  <key>CFBundleName</key><string>Guru-600 Screen</string>
  <key>CFBundleDisplayName</key><string>Guru-600 Screen</string>
  <key>CFBundleIdentifier</key><string>fr.marcmasse.guru-600-screen</string>
  <key>CFBundleExecutable</key><string>Guru-600 Screen</string>
  <key>CFBundleIconFile</key><string>applet</string>
  <key>CFBundlePackageType</key><string>APPL</string>
  <key>CFBundleInfoDictionaryVersion</key><string>6.0</string>
  <key>CFBundleShortVersionString</key><string>$V</string>
  <key>CFBundleVersion</key><string>$V</string>
  <key>LSMinimumSystemVersion</key><string>10.13</string>
  <key>NSHighResolutionCapable</key><true/>
  <key>CFBundleDevelopmentRegion</key><string>en</string>
</dict></plist>
PL
rm -rf "$A/Contents/Resources/Licences"; cp -R /Applications/Guru-600.app/Contents/Resources/Licences "$A/Contents/Resources/Licences"
codesign --force --deep -s - "$A" 2>&1 | tail -1
# le zip que télécharge l'installateur (make_screen_dmg.sh) : guru-600.com/telecharger/Guru-600-Screen-Mac.zip
rm -f $F/Partage/Guru-600-Screen-Mac.zip; (cd "$H/build" && ditto -c -k --keepParent "Guru-600 Screen.app" $F/Partage/Guru-600-Screen-Mac.zip)
lipo -info "$A/Contents/MacOS/Guru-600 Screen"
echo "$A"
