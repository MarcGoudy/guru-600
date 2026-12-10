#!/bin/zsh
# Guru-600 Screen pour Windows (5/12/2026), compilé depuis le Mac (comme make_windows.sh) : l'exécutable avec son icône
# et sa fiche de version (screen.rc), le dossier « Guru-600 Screen » et Partage/Guru-600-Screen-Windows.zip :
#   Guru-600 Screen\  Guru-600 Screen.exe, Licences\, LISEZMOI.txt / README.txt
set -e
F=~/Documents/FM-1; W=${0:A:h}; E=$F/fm1-emu-src; O=$W/build/Guru-600\ Screen
T=~/.rustup/toolchains/stable-aarch64-apple-darwin/bin
V=$(sed -n 's/^#define GURU_VERSION "\(.*\)".*/\1/p' $F/Felucca/firmware/src/guru_version.h)
sed -i '' "s/FILEVERSION .*/FILEVERSION ${V//./,},0/; s/PRODUCTVERSION .*/PRODUCTVERSION ${V//./,},0/; s/\"FileVersion\", \".*\"/\"FileVersion\", \"$V\"/; s/\"ProductVersion\", \".*\"/\"ProductVersion\", \"$V\"/" $W/screen.rc
(cd $W && x86_64-w64-mingw32-windres -c 1252 screen.rc -O coff -o screen-res.o)
cd $E
touch crates/fm1-live/src/bin/guru-screen.rs   # (sans changement de source, cargo ne relierait pas l'icône)
PATH="$T:$PATH" CARGO_TARGET_X86_64_PC_WINDOWS_GNU_LINKER=x86_64-w64-mingw32-gcc RUSTC=$T/rustc \
CARGO_TARGET_X86_64_PC_WINDOWS_GNU_RUSTFLAGS="-C link-arg=$W/screen-res.o" \
    $T/cargo build --release -p fm1-live --bin guru-screen --target x86_64-pc-windows-gnu 2>&1 | tail -1
rm -rf "$O"; mkdir -p "$O"
cp $E/target/x86_64-pc-windows-gnu/release/guru-screen.exe "$O/Guru-600 Screen.exe"
cp -R /Applications/Guru-600.app/Contents/Resources/Licences "$O/Licences"
cp $W/LISEZMOI.txt $W/README.txt "$O/"
rm -f $F/Partage/Guru-600-Screen-Windows.zip
(cd $W/build && zip -qr -X $F/Partage/Guru-600-Screen-Windows.zip "Guru-600 Screen")
echo $F/Partage/Guru-600-Screen-Windows.zip
