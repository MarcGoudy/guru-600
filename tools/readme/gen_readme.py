#!/usr/bin/env python3
"""Les sept pages GitHub du Guru-600 (README.md en anglais, README.xx.md) : un seul modèle, les textes par langue."""
from pathlib import Path

HERE = Path(__file__).resolve().parent
LANGS = [("en", "English", "README.md"), ("fr", "Français", "README.fr.md"), ("de", "Deutsch", "README.de.md"),
         ("es", "Español", "README.es.md"), ("it", "Italiano", "README.it.md"), ("zh", "中文", "README.zh.md"),
         ("ja", "日本語", "README.ja.md")]

T = {
"en": dict(
 tag="The Prophet-600, reborn in a pocket synth.",
 pitch="A free firmware that turns the M-VAVE FM-1 into a Prophet-600 emulator,<br>with 255 sounds, MORPH, a complete editor and apps for every screen.",
 new="<b>New in 1.7: Bluetooth MIDI, Wi-Fi, Ableton Link and m-bootloader, natively built in.</b> Play the FM-1 with no cable from an iPad, a phone or a computer, and in time with Ableton Live and every Link app.",
 alt_fm1="The M-VAVE FM-1 running the Guru-600",
 b_install="Install in your browser", b_editor="Open the editor", b_try="Try it without an FM-1", b_dl="Download the apps and guides",
 h_new="New in 1.7: wireless",
 n1t="Bluetooth MIDI", n1="The FM-1 shows up as a wireless MIDI keyboard on a phone, a tablet or a computer: an app plays its sounds, its keys play an app.",
 n2t="Wi-Fi", n2="Join your home network, or let the FM-1 create its own on stage, with no router. Choose the network in the editor: the FM-1 lists the ones it hears.",
 n3t="Ableton Link", n3="Set CLK to LINK: tempo, start and stop are shared with Ableton Live and every Link app, and the FM-1 starts on the next bar.",
 n_note="Wi-Fi and Bluetooth icons show their state at the top of the screen, as on a phone.",
 h_hi="Highlights",
 f1t="A real P600 voice", f1="Two oscillators with sync, a 24 dB filter with its own envelope, Poly-Mod, LFO, unison. Plus what 1982 could not do: high-pass, 12 dB slope, sub-oscillator, noise, a second LFO.",
 f2t="255 sounds", f2="The 100 Prophet-600 factory programs under their real names, 100 community sounds and 55 made for the Guru-600. Hold ENV and turn PRESETS: ten sounds a detent.",
 f3t="MORPH and MUTATE", f3="Glide from one sound to another with a single knob, or create a fresh variation of a sound in one gesture. Keep the result in one of your 55 places.",
 f4t="Chords, scales and a sequencer", f4="A chord memory, scales, an arpeggiator and a 64-step sequencer over four tracks, with songs and projects.",
 f5t="Readable from across the room", f5="The value you turn shows in big type. A screen reader speaks the FM-1 for blind and visually impaired players.",
 f6t="A whole studio", f6="Four tracks, thirteen more sound engines, a mixer, an equalizer per sound, effects. Your MIDI keyboard's knobs work at once.",
 h_pages="Every page comes alive", alt_wall="Twelve pages of the Guru-600, each with its own animated visual",
 pages="Each page draws what you are shaping: the envelope, the LFO, the filter, the reverb, the spectrum of what you play.",
 h_ed="The editor", alt_ed="The Guru-600 editor",
 ed="The whole FM-1 on your computer's screen, as a panel inspired by the Prophet-600, with a keyboard: the sounds, the sequencer, the song, the effects, the mix, the projects, the samples, a complete backup, the Wi-Fi and every setting. It runs in the browser, or as an application for Mac and Windows, in 7 languages.",
 nofm1="<b>No FM-1 yet?</b> The Guru-600 also runs on its own, on a Mac, a PC, a tablet or a phone:",
 h_go="Get started in 3 steps",
 s1t="Connect", s1="Plug the FM-1 into the computer with a USB <b>data</b> cable.",
 s2t="Open", s2="Open <a href=\"https://marcgoudy.github.io/guru-600/\">the installation page</a> in Chrome, Edge, Brave or Opera.",
 s3t="Install", s3="Press <b>Install</b> and keep the cable plugged in: the page does the one, two or three steps your FM-1 needs.",
 rel="The user guide (PDF, 7 languages), the editor and the Mac and Windows applications are in the <a href=\"https://github.com/MarcGoudy/guru-600/releases/latest\">latest release</a>.",
 h_q="Questions",
 q1="Can I go back to the official firmware?", a1="Yes, at any time: install M-VAVE's firmware again with M-VAVE's own updater. Back up first with the editor's BACKUP page: when you come back to the Guru-600, you find the FM-1 exactly as you left it.",
 q2="Will I lose my music when I update?", a2="No: a new version keeps your sounds, projects and settings. The editor tells you when a new version is out and installs it in place.",
 q3="Which Wi-Fi networks work?", a3="2.4 GHz networks with WPA2, or WPA2/WPA3 mixed: most home boxes offer one. A 5 or 6 GHz-only network is invisible to the FM-1. The password is typed in the editor and sent over USB; the FM-1 keeps only the key made from it.",
 q4="Does the editor work without the cable?", a4="Not yet: the editor talks to the FM-1 over USB. Bluetooth carries notes, knobs and the clock; Wi-Fi carries Ableton Link. The editor without a cable is planned for a coming update.",
 q5="Which browsers work?", a5="Chrome, Edge, Brave, Opera and other browsers based on Chrome. Safari cannot talk to the FM-1.",
 q6="Does my MIDI keyboard work with it?", a6="Yes, by USB, on the MIDI socket or over Bluetooth. An Arturia KeyStep works as it comes out of the box: its knobs turn the FM-1's knobs, the filter, the envelope and a four-track mixer.",
 q7="Is it safe?", a7="The Guru-600 is tested on the FM-1 and no fault is known to date. Like all free software, it comes without warranty: the author accepts no responsibility if your FM-1 is damaged or misbehaves.",
 h_bug="A bug, an idea?",
 bug="Tell us in the <a href=\"https://github.com/MarcGoudy/guru-600/issues\">Issues</a> (bugs) or the <a href=\"https://github.com/MarcGoudy/guru-600/discussions\">Discussions</a> (ideas). Without a GitHub account: guru600fm1@gmail.com.",
 h_cr="Credits and license",
 cr="The Guru-600 is made by Marc Massé, on <a href=\"https://github.com/hugelton/Felucca\">Felucca</a> by Leo Kuroshita, whose four tracks, sound engines, sequencer and effects it keeps. Its wireless parts come from <a href=\"https://github.com/charlesvestal/fm1-base\">fm1-base</a> (Charles Vestal), the Optimist radio stack (Henri David) and Arctic Scream (PolarPatch); it starts with <a href=\"https://github.com/jvitkauskas/m-bootloader\">m-bootloader</a> (Julius Vitkauskas). It is free software under the <b>GNU GPL-3.0</b>: this repository holds its full source code, its tools and the FM-1 emulator. To build the firmware, see <a href=\"firmware/BUILDING.md\">firmware/BUILDING.md</a>.",
 tm="Prophet-600 is a trademark of its owner; the Guru-600 is not affiliated with Sequential. M-VAVE and FM-1 are trademarks of their respective owners. Ableton Link is a trademark of Ableton.",
),
"fr": dict(
 tag="Le Prophet-600 renaît dans un synthé de poche.",
 pitch="Un firmware gratuit qui transforme le M-VAVE FM-1 en émulateur du Prophet-600,<br>avec 255 sons, MORPH, un éditeur complet et des applications pour tous les écrans.",
 new="<b>Nouveau en 1.7 : Bluetooth MIDI, Wi-Fi, Ableton Link et m-bootloader nativement intégré.</b> Pilotez le FM-1 sans câble depuis un iPad, un téléphone ou un ordinateur, et jouez en rythme avec Ableton Live et les applications Link.",
 alt_fm1="Le M-VAVE FM-1 avec le Guru-600",
 b_install="Installer dans le navigateur", b_editor="Ouvrir l'éditeur", b_try="L'essayer sans FM-1", b_dl="Télécharger les applications et les guides",
 h_new="Nouveau en 1.7 : sans fil",
 n1t="Bluetooth MIDI", n1="Le FM-1 apparaît comme un clavier MIDI sans fil sur un téléphone, une tablette ou un ordinateur : une application joue ses sons, ses touches jouent une application.",
 n2t="Wi-Fi", n2="Rejoignez votre box, ou laissez le FM-1 créer son propre réseau sur scène, sans box. Choisissez le réseau dans l'éditeur : le FM-1 liste ceux qu'il entend.",
 n3t="Ableton Link", n3="Réglez CLK sur LINK : tempo, départ et arrêt sont partagés avec Ableton Live et toutes les applications Link, et le FM-1 part à la mesure suivante.",
 n_note="Les icônes Wi-Fi et Bluetooth montrent leur état en haut de l'écran, comme sur un téléphone.",
 h_hi="Points forts",
 f1t="Une vraie voix P600", f1="Deux oscillateurs avec synchronisation, un filtre 24 dB avec son enveloppe, la Poly-Mod, un LFO, l'unisson. Et ce que 1982 ne permettait pas : passe-haut, pente 12 dB, sous-oscillateur, bruit, second LFO.",
 f2t="255 sons", f2="Les 100 programmes d'usine du Prophet-600 sous leurs vrais noms, 100 sons de la communauté et 55 créés pour le Guru-600. ENV maintenu + PRESETS : dix sons par cran.",
 f3t="MORPH et MUTATE", f3="Passez d'un son à un autre avec un seul bouton, ou créez une variante d'un son en un geste. Gardez le résultat dans l'une de vos 55 places.",
 f4t="Accords, gammes et séquenceur", f4="Une mémoire d'accords, des gammes, un arpégiateur et un séquenceur de 64 pas sur quatre pistes, avec morceaux et projets.",
 f5t="Lisible de loin", f5="La valeur que vous tournez s'affiche en grand. Un lecteur d'écran fait parler le FM-1 pour les musiciens aveugles et malvoyants.",
 f6t="Tout un studio", f6="Quatre pistes, treize autres moteurs sonores, une table de mixage, un égaliseur par son, des effets. Les boutons de votre clavier MIDI fonctionnent tout de suite.",
 h_pages="Chaque page s'anime", alt_wall="Douze pages du Guru-600, chacune avec son visuel animé",
 pages="Chaque page dessine ce que vous réglez : l'enveloppe, le LFO, le filtre, la réverbération, le spectre de ce que vous jouez.",
 h_ed="L'éditeur", alt_ed="L'éditeur Guru-600",
 ed="Tout le FM-1 sur l'écran de l'ordinateur, sous la forme d'une façade inspirée du Prophet-600, avec un clavier : les sons, le séquenceur, le morceau, les effets, le mixage, les projets, les échantillons, une sauvegarde complète, le Wi-Fi et tous les réglages. Dans le navigateur, ou en application pour Mac et Windows, en 7 langues.",
 nofm1="<b>Pas encore de FM-1 ?</b> Le Guru-600 tourne aussi tout seul, sur Mac, PC, tablette ou téléphone :",
 h_go="Démarrer en 3 étapes",
 s1t="Brancher", s1="Branchez le FM-1 à l'ordinateur avec un câble USB <b>de données</b>.",
 s2t="Ouvrir", s2="Ouvrez <a href=\"https://marcgoudy.github.io/guru-600/\">la page d'installation</a> dans Chrome, Edge, Brave ou Opera.",
 s3t="Installer", s3="Cliquez sur <b>Installer</b> et gardez le câble branché : la page fait les une, deux ou trois étapes dont votre FM-1 a besoin.",
 rel="La notice (PDF, 7 langues), l'éditeur et les applications pour Mac et Windows sont dans la <a href=\"https://github.com/MarcGoudy/guru-600/releases/latest\">dernière version publiée</a>.",
 h_q="Questions",
 q1="Puis-je revenir au firmware officiel ?", a1="Oui, à tout moment : réinstallez le firmware de M-VAVE avec son outil de mise à jour. Sauvegardez d'abord avec la page BACKUP de l'éditeur : en revenant au Guru-600, vous retrouvez le FM-1 exactement tel que vous l'aviez laissé.",
 q2="Vais-je perdre ma musique en mettant à jour ?", a2="Non : une nouvelle version garde vos sons, projets et réglages. L'éditeur vous prévient quand une nouvelle version sort et l'installe sur place.",
 q3="Quels réseaux Wi-Fi fonctionnent ?", a3="Les réseaux 2,4 GHz en WPA2, ou WPA2/WPA3 mixte : la plupart des box en proposent un. Un réseau seulement 5 ou 6 GHz est invisible pour le FM-1. Le mot de passe se tape dans l'éditeur et part par l'USB ; le FM-1 n'en garde que la clé.",
 q4="L'éditeur fonctionne-t-il sans le câble ?", a4="Pas encore : l'éditeur parle au FM-1 par l'USB. Le Bluetooth transporte les notes, les boutons et l'horloge ; le Wi-Fi transporte Ableton Link. L'éditeur sans câble est prévu pour une prochaine mise à jour.",
 q5="Quels navigateurs fonctionnent ?", a5="Chrome, Edge, Brave, Opera et les autres navigateurs basés sur Chrome. Safari ne peut pas communiquer avec le FM-1.",
 q6="Mon clavier MIDI fonctionne-t-il avec ?", a6="Oui, en USB, sur la prise MIDI ou en Bluetooth. Un Arturia KeyStep fonctionne tel qu'il sort de la boîte : ses boutons tournent ceux du FM-1, le filtre, l'enveloppe et une table de mixage à quatre pistes.",
 q7="Est-ce sans risque ?", a7="Le Guru-600 est testé sur le FM-1 et aucun défaut n'est connu à ce jour. Comme tout logiciel libre, il est fourni sans garantie : l'auteur décline toute responsabilité si votre FM-1 est endommagé ou se comporte mal.",
 h_bug="Un bug, une idée ?",
 bug="Dites-le-nous dans les <a href=\"https://github.com/MarcGoudy/guru-600/issues\">Issues</a> (bugs) ou les <a href=\"https://github.com/MarcGoudy/guru-600/discussions\">Discussions</a> (idées). Sans compte GitHub : guru600fm1@gmail.com.",
 h_cr="Crédits et licence",
 cr="Le Guru-600 est réalisé par Marc Massé, à partir de <a href=\"https://github.com/hugelton/Felucca\">Felucca</a> de Leo Kuroshita, dont il garde les quatre pistes, les moteurs sonores, le séquenceur et les effets. Ses parties sans fil viennent de <a href=\"https://github.com/charlesvestal/fm1-base\">fm1-base</a> (Charles Vestal), de la pile radio Optimist (Henri David) et d'Arctic Scream (PolarPatch) ; il démarre avec <a href=\"https://github.com/jvitkauskas/m-bootloader\">m-bootloader</a> (Julius Vitkauskas). C'est un logiciel libre sous licence <b>GNU GPL-3.0</b> : ce dépôt contient tout son code source, ses outils et l'émulateur du FM-1. Pour compiler le firmware, voir <a href=\"firmware/BUILDING.md\">firmware/BUILDING.md</a>.",
 tm="Prophet-600 est une marque de son propriétaire ; le Guru-600 n'est pas affilié à Sequential. M-VAVE et FM-1 sont des marques de leurs propriétaires respectifs. Ableton Link est une marque d'Ableton.",
),
}

RESCUE = {"en": ["Built-in rescue: m-bootloader", "Installed with the Guru-600, it watches over the FM-1 from the very start. Hold <b>PLAY</b> while switching on for a recovery menu, or <b>REC</b> for update mode: a firmware can be put back even if the FM-1 no longer starts.", " And if an install is ever interrupted, the built-in m-bootloader lets you put a firmware back: hold REC while switching on."], "fr": ["Secours intégré : m-bootloader", "Installé avec le Guru-600, il veille sur le FM-1 dès l'allumage. <b>PLAY</b> maintenu à l'allumage ouvre un menu de secours, <b>REC</b> le mode mise à jour : on peut réinstaller un firmware même si le FM-1 ne démarre plus.", " Et si une installation était interrompue, m-bootloader, intégré, permet de remettre un firmware : maintenez REC à l'allumage."], "de": ["Eingebaute Rettung: m-bootloader", "Er wird mit dem Guru-600 installiert und wacht vom Einschalten an über den FM-1. <b>PLAY</b> beim Einschalten gedrückt halten öffnet ein Rettungsmenü, <b>REC</b> den Update-Modus: Eine Firmware lässt sich auch dann wieder aufspielen, wenn der FM-1 nicht mehr startet.", " Und falls eine Installation einmal unterbrochen wird, lässt sich mit dem eingebauten m-bootloader eine Firmware zurückspielen: REC beim Einschalten gedrückt halten."], "es": ["Rescate integrado: m-bootloader", "Se instala con el Guru-600 y vigila el FM-1 desde el encendido. Mantén <b>PLAY</b> al encender para un menú de rescate, o <b>REC</b> para el modo de actualización: se puede reinstalar un firmware aunque el FM-1 ya no arranque.", " Y si alguna vez se interrumpe una instalación, el m-bootloader integrado permite volver a poner un firmware: mantén REC al encender."], "it": ["Soccorso integrato: m-bootloader", "Installato con il Guru-600, veglia sull’FM-1 fin dall’accensione. Tieni premuto <b>PLAY</b> all’accensione per un menu di soccorso, o <b>REC</b> per la modalità di aggiornamento: si può reinstallare un firmware anche se l’FM-1 non si avvia più.", " E se un’installazione venisse interrotta, l’m-bootloader integrato permette di rimettere un firmware: tieni premuto REC all’accensione."], "zh": ["内置救援：m-bootloader", "它随 Guru-600 一起安装，从开机起就守护 FM-1。开机时按住 <b>PLAY</b> 进入救援菜单，按住 <b>REC</b> 进入更新模式：即使 FM-1 无法启动，也能重新安装固件。", " 如果安装意外中断，内置的 m-bootloader 也能让你重新装回固件：开机时按住 REC。"], "ja": ["内蔵レスキュー：m-bootloader", "Guru-600 と一緒にインストールされ、電源を入れた瞬間から FM-1 を見守ります。<b>PLAY</b> を押しながら電源を入れるとレスキューメニュー、<b>REC</b> ならアップデートモード：FM-1 が起動しなくなってもファームウェアを入れ直せます。", " また、インストールが中断しても、内蔵の m-bootloader でファームウェアを入れ直せます：REC を押しながら電源を入れてください。"]}
from tr_why import W                         # (the section "What is it for?", every language)
try:                                         # (de, es, it, zh, ja: tr_other.py)
    from tr_other import TR
    T.update(TR)
except ImportError:
    pass

BTN = {"en": "", "fr": "-fr", "de": "-de", "es": "-es", "it": "-it", "zh": "-zh", "ja": "-ja"}


def page(code):
    t = {**T["en"], **T.get(code, {}), **W[code]}
    t["rt"], t["r"] = RESCUE[code][0], RESCUE[code][1]
    t["a7"] = t["a7"] + RESCUE[code][2]
    bar = " · ".join(f"<b>{n}</b>" if c == code else f'<a href="{f}">{n}</a>' for c, n, f in LANGS)
    s = BTN[code]
    cell = lambda img, alt, title, body: (f'<td width="33%" valign="top" align="center"><img src="media/{img}.webp" width="240" alt="{alt}">'
                                          f'<br><br><b>{title}</b><br><sub>{body}</sub></td>')
    qa = "\n\n".join(f"<details>\n<summary><b>{t['q%d' % k]}</b></summary>\n<br>\n{t['a%d' % k]}\n</details>" for k in range(1, 8))
    return f'''<p align="center">
{bar}
</p>

<br>

<p align="center"><img src="media/banner-{code}.png" alt="Guru-600, a Prophet-600 tribute" width="100%"></p>

<h3 align="center">{t["tag"]}</h3>

<p align="center">{t["pitch"]}</p>

<p align="center">
<a href="https://github.com/MarcGoudy/guru-600/releases/latest"><img src="https://img.shields.io/github/v/release/MarcGoudy/guru-600?style=flat-square&label=version&color=d65440" alt="Version"></a>
<a href="https://github.com/MarcGoudy/guru-600/releases"><img src="https://img.shields.io/github/downloads/MarcGoudy/guru-600/total?style=flat-square&label=downloads&color=2e9e5b" alt="Downloads"></a>
<a href="LICENSE"><img src="https://img.shields.io/badge/license-GPL--3.0-3a8fd9?style=flat-square" alt="GPL-3.0"></a>
<a href="https://github.com/MarcGoudy/guru-600/stargazers"><img src="https://img.shields.io/github/stars/MarcGoudy/guru-600?style=flat-square&color=e0a526" alt="Stars"></a>
<img src="https://img.shields.io/badge/languages-7-8b5cf6?style=flat-square" alt="7 languages">
</p>

<p align="center">{t["new"]}</p>

<br>

<p align="center"><img src="media/fm1-guru-600.webp" alt="{t["alt_fm1"]}" width="760"></p>

<br>

<p align="center">
<a href="https://marcgoudy.github.io/guru-600/"><img src="media/btn-install{s}.png" alt="{t["b_install"]}" width="200"></a>&nbsp;
<a href="https://guru-600.com/editor/"><img src="media/btn-editor{s}.png" alt="{t["b_editor"]}" width="200"></a>&nbsp;
<a href="https://guru-600.com/app/"><img src="media/btn-try{s}.png" alt="{t["b_try"]}" width="200"></a>&nbsp;
<a href="https://github.com/MarcGoudy/guru-600/releases/latest"><img src="media/btn-download{s}.png" alt="{t["b_dl"]}" width="200"></a>
</p>

<br>

## {t["h_new"]}

<table>
<tr>
{cell("n-bluetooth", t["n1t"], t["n1t"], t["n1"])}
{cell("n-wifi", t["n2t"], t["n2t"], t["n2"])}
{cell("n-link", t["n3t"], t["n3t"], t["n3"])}
</tr>
</table>

<p align="center"><sub>{t["n_note"]}</sub></p>

<p align="center"><b>{t["rt"]}</b><br>{t["r"]}</p>

<br>

## {t["h_why"]}

{t["why"]}

- **{t["w1t"]}**<br>{t["w1"]}
- **{t["w2t"]}**<br>{t["w2"]}
- **{t["w3t"]}**<br>{t["w3"]}
- **{t["w4t"]}**<br>{t["w4"]}

<br>

## {t["h_hi"]}

<table>
<tr>
{cell("f-p600", t["f1t"], t["f1t"], t["f1"])}
{cell("f-sounds", t["f2t"], t["f2t"], t["f2"])}
{cell("f-morph", t["f3t"], t["f3t"], t["f3"])}
</tr>
<tr>
{cell("f-chords", t["f4t"], t["f4t"], t["f4"])}
{cell("f-big", t["f5t"], t["f5t"], t["f5"])}
{cell("f-mixer", t["f6t"], t["f6t"], t["f6"])}
</tr>
</table>

<br>

## {t["h_pages"]}

<p align="center"><img src="media/pages-wall.webp" alt="{t["alt_wall"]}" width="100%"></p>

<p align="center"><sub>{t["pages"]}</sub></p>

<br>

## {t["h_ed"]}

<p align="center"><img src="media/editor.webp" alt="{t["alt_ed"]}" width="820"></p>

{t["ed"]}

{t["nofm1"]} <a href="https://guru-600.com/app/">guru-600.com/app</a>.

<br>

## {t["h_go"]}

<table>
<tr>
<td width="33%" align="center"><h1>1</h1><b>{t["s1t"]}</b><br><sub>{t["s1"]}</sub></td>
<td width="33%" align="center"><h1>2</h1><b>{t["s2t"]}</b><br><sub>{t["s2"]}</sub></td>
<td width="33%" align="center"><h1>3</h1><b>{t["s3t"]}</b><br><sub>{t["s3"]}</sub></td>
</tr>
</table>

<p align="center"><sub>{t["rel"]}</sub></p>

<br>

## {t["h_q"]}

{qa}

<br>

## {t["h_bug"]}

{t["bug"]}

<br>

## {t["h_cr"]}

{t["cr"]}

<sub>{t["tm"]}</sub>
'''


if __name__ == "__main__":
    for code, _, f in LANGS:
        if code in T:
            (HERE / f).write_text(page(code), encoding="utf-8")
            print(f)
