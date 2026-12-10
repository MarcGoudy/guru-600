# 3 · The Guru-600 application on a Mac: Guru-600 Emulator and Guru-600 Screen (1.6.0: the two in one application)
APPKEYS = [("A W S E D F T G Y H U J K O L P ; '", "the keys, from C4 (A) up to F5 (')", "les touches, du C4 (A) au F5 (')"),
           ("← / →", "OCT− / OCT+", "OCT− / OCT+"), ("Space", "PLAY", "PLAY"), ("R", "REC", "REC"),
           ("1 2 3 4 5", "FX, SEL, ENV, LFO, EDIT", "FX, SEL, ENV, LFO, EDIT"),
           ("6 7 8 9 0", "GLO, HOME, SAVE, ARP, SEQ", "GLO, HOME, SAVE, ARP, SEQ"),
           ("[ / ]", "turn SELECT", "tourner SELECT"), ("- / =", "turn PRESETS", "tourner PRESETS"),
           (", / .", "turn ALGORITHM", "tourner ALGORITHM"),
           ("ctrl ⌘ F", "full screen", "plein écran"), ("Esc", "leave full screen", "quitter le plein écran"),
           ("⌘ Q", "quit (the memory is kept)", "quitter (la mémoire est gardée)")]
CH("app", "The Guru-600 application on a Mac", "L'application Guru-600 sur Mac",
 P2("<b>Guru-600.app</b> has two modes. <b>Guru-600 Emulator</b> runs the Guru-600 firmware in an FM-1 emulator on the Mac: "
    "everything in this guide works in it, to explore the Guru-600 before installing it, prepare sounds, learn the pages or play without the device. "
    "<b>Guru-600 Screen</b> shows the screen of your own FM-1, connected by USB, large and sharp.",
    "<b>Guru-600.app</b> a deux modes. <b>Guru-600 Emulator</b> fait tourner le firmware Guru-600 dans un émulateur du FM-1 sur le Mac : "
    "tout ce que décrit cette notice y fonctionne, pour découvrir le Guru-600 avant de l'installer, préparer des sons, apprendre les pages ou jouer sans l'appareil. "
    "<b>Guru-600 Screen</b> affiche l'écran de votre propre FM-1, branché en USB, en grand et net.") +
 BOX("note", ("It runs on Macs with Apple silicon or Intel, from macOS 10.13 (High Sierra).",
              "Elle fonctionne sur les Mac à puce Apple ou Intel, à partir de macOS 10.13 (High Sierra).")) +
 H3("Installing and opening it", "L'installer et l'ouvrir") +
 STEPS([('Download <b>Guru-600-Installer-Mac.dmg</b> from guru-600.com and open it.',
         'Téléchargez <b>Guru-600-Installer-Mac.dmg</b> sur guru-600.com et ouvrez-le.'),
        ('Double-click <b>Installer Guru-600</b>. The Mac warns that this file comes from the Internet: click <b>Open Anyway</b>.',
         "Double-cliquez sur <b>Installer Guru-600</b>. Le Mac prévient que ce fichier vient d'Internet : cliquez sur <b>Ouvrir quand même</b>."),
        ('In the window that opens, click <b>▶</b> at the top right, then <b>Install</b>: the Guru-600 is downloaded, installed in the Applications folder and opened.',
         "Dans la fenêtre qui s'ouvre, cliquez sur <b>▶</b> en haut à droite, puis sur <b>Installer</b> : le Guru-600 est téléchargé, installé dans le dossier Applications et ouvert.")]) +
 BOX("note", ('The Guru-600 is free and not certified by Apple, which is why it goes through this small installer. Afterwards, open it from the Applications folder like any other application.',
              "Le Guru-600 est gratuit et n'est pas certifié par Apple : c'est pour cela qu'il passe par ce petit installateur. Ensuite, ouvrez-le depuis le dossier Applications, comme toute autre application.")) +
 H3("Choosing a mode", "Choisir un mode") +
 '<div class="split">' + shot("img/app_start.png", "The application's first page: the FM-1 drawn in wire, EMULATOR and SCREEN.", "La première page de l'application : le FM-1 dessiné en fil de fer, EMULATOR et SCREEN.", 300) + '<div>' +
 P2("Each time it opens, the application draws the FM-1 in wire, with two buttons under it. Click <b>EMULATOR</b>: the emulator comes over the wire and starts, as an FM-1 that is switched on. "
    "Click <b>SCREEN</b>: the same, then the view zooms onto the FM-1's screen.",
    "À chaque ouverture, l'application dessine le FM-1 en fil de fer, avec deux boutons dessous. Cliquez sur <b>EMULATOR</b> : l'émulateur se dessine par-dessus le fil de fer et démarre, comme un FM-1 qu'on allume. "
    "Cliquez sur <b>SCREEN</b> : de même, puis la vue zoome sur l'écran du FM-1.") +
 '</div></div>' +
 LI([("<b>Double-click the screen</b>, the emulator's or Screen's: the other mode, with a zoom.",
      "<b>Double-cliquez sur l'écran</b>, celui de l'émulateur ou celui de Screen : l'autre mode, avec un zoom."),
     ("<b>Mode</b> › <b>Guru-600 Emulator</b> or <b>Guru-600 Screen</b>: the same, from the menu.",
      "<b>Mode</b> › <b>Guru-600 Emulator</b> ou <b>Guru-600 Screen</b> : de même, par le menu."),
     ("<b>Its icon</b>, in the Dock, changes with the mode; in Screen, it takes the colour of the FM-1's palette (MENU › DISPLAY › COLOR).",
      "<b>Son icône</b>, dans le Dock, change avec le mode ; en Screen, elle prend la couleur de la palette du FM-1 (MENU › DISPLAY › COLOR).")]) +
 H3("On the desk", "Sur le bureau") +
 shot("img/app_emulator.png", "Guru-600 Emulator on the desk.", "Guru-600 Emulator sur le bureau.", 520) +
 P2("The machine, or its screen alone, lies directly on the desk, with its shadow, without a window around it. It opens large, in the middle of the screen.",
    "La machine, ou son écran seul, est posée directement sur le bureau, avec son ombre, sans fenêtre autour. Elle s'ouvre en grand, au milieu de l'écran.") +
 LI([("<b>To move it</b>: drag it by its body (in Screen, by its screen).",
      "<b>Pour la déplacer</b> : faites-la glisser par son boîtier (en Screen, par son écran)."),
     ("<b>To make it larger or smaller</b>: bring the pointer near its bottom right corner: a tab comes out from under it; drag that tab. The top left corner stays in place. At the next opening, it is large again.",
      "<b>Pour l'agrandir ou la réduire</b> : approchez le pointeur de son coin en bas à droite : une languette sort de dessous ; faites-la glisser. Le coin en haut à gauche reste en place. À l'ouverture suivante, elle redevient grande."),
     ("<b>Full screen</b>: <b>Mode</b> › <b>Full Screen</b>, or ctrl ⌘ F. The background turns black and the machine, or its screen, takes the whole screen. <b>Esc</b>, or the same menu, brings everything back as it was. The menu bar and the Dock come back when the pointer reaches them.",
      "<b>Plein écran</b> : <b>Mode</b> › <b>Plein écran</b>, ou ctrl ⌘ F. Le fond devient noir et la machine, ou son écran, prend tout l'écran. <b>Échap</b>, ou le même menu, remet tout comme avant. La barre des menus et le Dock reviennent quand le pointeur les atteint."),
     ("<b>Help</b> › <b>Shortcuts and Gestures…</b> lists all of this, with the keys of the Mac's keyboard.",
      "<b>Aide</b> › <b>Raccourcis et gestes…</b> rappelle tout cela, avec les touches du clavier du Mac.")]) +
 H3("Playing with the mouse", "Jouer à la souris") +
 LI([("<b>Buttons and keys</b>: click. Hold the mouse button down to hold them; drag across the keys for a glissando.",
      "<b>Boutons et touches</b> : cliquez. Gardez le bouton de la souris enfoncé pour les maintenir ; glissez sur les touches pour un glissando."),
     ("<b>Knobs</b> (SELECT, PRESETS, ALGORITHM, KNOB 1 to 4, MASTER): drag up or down on them, or scroll over them with the wheel or the trackpad. Up turns clockwise.",
      "<b>Boutons rotatifs</b> (SELECT, PRESETS, ALGORITHM, KNOB 1 à 4, MASTER) : glissez dessus vers le haut ou le bas, ou faites défiler avec la molette ou le trackpad au-dessus d'eux. Vers le haut revient à tourner vers la droite."),
     ("<b>Double tap</b>: two quick clicks on the same button.", "<b>Double appui</b> : deux clics rapides sur le même bouton."),
     ("<b>Quick screens</b> (chapter {ch:layers}): hold the button for more than 1 s, then let go: the quick screen stays "
      "open, and you can click its keys and knobs. Click the button again to close it.",
      "<b>Écrans rapides</b> (chapitre {ch:layers}) : maintenez le bouton plus de 1 s et relâchez : l'écran rapide reste "
      "ouvert, et vous pouvez cliquer sur ses touches et ses boutons. Cliquez de nouveau sur le bouton pour le fermer."),
     ("<b>Two controls at once</b> (GLO + PLAY, OCT− + OCT+…): hold one with the computer keyboard and click the other.",
      "<b>Deux commandes à la fois</b> (GLO + PLAY, OCT− + OCT+…) : maintenez l'une avec le clavier de l'ordinateur et cliquez sur l'autre.")]) +
 H3("Playing with the computer keyboard", "Jouer au clavier de l'ordinateur") +
 table([("Mac key", "Touche du Mac"), ("FM-1", "FM-1")], [[f"<b>{e(a)}</b>", (b, c)] for a, b, c in APPKEYS]) +
 P2("KNOB 1 to 4 and MASTER can only be turned with the mouse. The letters refer to key positions on a QWERTY keyboard; on an AZERTY keyboard, use the keys in the same positions.",
    "KNOB 1 à 4 et MASTER se tournent à la souris uniquement. Les lettres suivent la position des touches d'un clavier QWERTY ; sur un clavier AZERTY, ce sont les touches situées aux mêmes endroits.") +
 H3("A MIDI keyboard", "Un clavier MIDI") +
 P2("Every MIDI keyboard or controller connected to the Mac <b>before you open the application</b> plays it. If you connect one later, quit the application and open it again. Its mod wheel and knobs work as described in chapter {ch:midi}.",
    "Tout clavier ou contrôleur MIDI branché au Mac <b>avant d'ouvrir l'application</b> la fait jouer. S'il est branché après, quittez l'application et rouvrez-la. Sa molette et ses boutons rotatifs fonctionnent comme décrit au chapitre {ch:midi}.") +
 H3("With your FM-1", "Avec votre FM-1") +
 P2("Install the Guru-600 <b>1.6.0</b> or later on the FM-1 (chapter {ch:install}), then connect it to the Mac by USB, with a data cable. The application finds it by itself, in both modes.",
    "Installez le Guru-600 <b>1.6.0</b> ou plus récent sur le FM-1 (chapitre {ch:install}), puis branchez-le au Mac en USB, avec un câble de données. L'application le trouve d'elle-même, dans les deux modes.") +
 P2("The emulator also finds it over Wi-Fi, without a cable, once the FM-1 has joined the Mac's network MIDI session (chapter {ch:net}). Screen needs the USB cable.",
    "L'émulateur le trouve aussi par le Wi-Fi, sans câble, une fois le FM-1 entré dans la session MIDI réseau du Mac (chapitre {ch:net}). Screen demande le câble USB.") +
 H4("The emulator becomes your FM-1", "L'émulateur devient votre FM-1") +
 P2("As soon as the application finds the FM-1, in both modes, once; meanwhile the emulator's screen says SYNCING WITH THE FM-1. Then switching between the two modes is instant:",
    "Dès que l'application trouve le FM-1, dans les deux modes, une fois ; pendant ce temps, l'écran de l'émulateur indique SYNCING WITH THE FM-1. Ensuite, le passage d'un mode à l'autre est instantané :") +
 STEPS([("By the cable, the FM-1 keeps what it is playing, and starts again in a moment (playback stops).",
         "Par le câble, le FM-1 garde ce qu'il joue, et redémarre en un instant (la lecture s'arrête)."),
        ("Its whole memory is read and put into the emulator: sounds, music, projects, settings, places, samples. The emulator starts again with it.",
         "Toute sa mémoire est lue et mise dans l'émulateur : sons, musique, projets, réglages, places, échantillons. L'émulateur redémarre avec elle."),
        ("From then on, the two machines go together: what you do on one, keys, buttons, knobs, pages, is done on the other.",
         "Dès lors, les deux machines vont ensemble : ce que vous faites sur l'une, touches, boutons, boutons rotatifs, pages, se fait sur l'autre.")]) +
 P2("Without a cable, the emulator links to the FM-1 over Wi-Fi, like the editor, once MENU › NETWORK › MIDI shows CONNECTED: the FM-1 keeps what it is playing without starting again, the emulator reads its memory, and both go back to HOME. Then the two machines go together, as with the cable.",
    "Sans câble, l'émulateur se relie au FM-1 par le Wi-Fi, comme l'éditeur, une fois MENU › NETWORK › MIDI sur CONNECTED : le FM-1 garde ce qu'il joue sans redémarrer, l'émulateur lit sa mémoire, et les deux reviennent à HOME. Ensuite, les deux machines vont ensemble, comme par le câble.") +
 BOX("warn", ("If you have already played on the emulator when you connect the FM-1, a window says <b>Attention</b>: the emulator's content is about to be replaced by the FM-1's. "
              "Click <b>Back Up First…</b> to save it in a file first (the emulator keeps what it is playing, then the file is written), or <b>Replace Without Backup</b>. "
              "If the FM-1 is already connected when the application opens, the emulator starts directly with the FM-1's memory.",
              "Si vous avez déjà joué sur l'émulateur quand vous branchez le FM-1, une fenêtre indique <b>Attention</b> : le contenu de l'émulateur va être remplacé par celui du FM-1. "
              "Cliquez sur <b>Sauvegarder d'abord…</b> pour l'enregistrer d'abord dans un fichier (l'émulateur garde ce qu'il joue, puis le fichier est écrit), ou sur <b>Remplacer sans sauvegarder</b>. "
              "Si le FM-1 est déjà branché à l'ouverture de l'application, l'émulateur démarre directement avec la mémoire du FM-1.")) +
 LI([("<b>Audio</b> › <b>Sound from the FM-1</b> (the default): the FM-1 plays, the emulator is silent. <b>Sound from the computer</b>: the emulator plays through the Mac, the FM-1 is silent.",
      "<b>Audio</b> › <b>Son du FM-1</b> (par défaut) : le FM-1 joue, l'émulateur se tait. <b>Son de l'ordinateur</b> : l'émulateur joue par le Mac, le FM-1 se tait."),
     ("With the sound from the computer, the FM-1 is silent, but its HOME graph keeps following what you play.",
      "Avec le son de l'ordinateur, le FM-1 se tait, mais son graphe de HOME continue de suivre ce que vous jouez."),
     ("The emulator's screen is always sharp and smooth: the computer draws it. Over Wi-Fi, only the gestures travel.",
      "L'écran de l'émulateur est toujours net et fluide : c'est l'ordinateur qui le dessine. Par le Wi-Fi ne passent que les gestes."),
     ("If a gesture gets lost on the way, the emulator goes straight back to the same page as the FM-1.",
      "Si un geste se perd en route, l'émulateur se remet aussitôt à la même page que le FM-1.")]) +
 H4("Guru-600 Screen", "Guru-600 Screen") +
 '<div class="split">' + shot("img/app_screen.png", "Guru-600 Screen: the FM-1's screen, large.", "Guru-600 Screen : l'écran du FM-1, en grand.", 240) + '<div>' +
 P2("In Screen, the application shows the FM-1's screen as the Guru-600 draws it: every page, every animation, in its own colours, line by line as it moves, then whole once it is still, so that the picture is always exact. "
    "The FM-1 stays in your hands: you play it and set it as usual. Its sound is the FM-1's own.",
    "En Screen, l'application affiche l'écran du FM-1 tel que le Guru-600 le dessine : chaque page, chaque animation, dans ses propres couleurs, ligne par ligne quand il bouge, puis en entier une fois immobile, pour que l'image soit toujours exacte. "
    "Le FM-1 reste entre vos mains : vous le jouez et le réglez comme d'habitude. Le son est celui du FM-1.") +
 '</div></div>' +
 LI([("<b>On a tablet or a phone</b> (iPhone, iPad, Android): the web version, below.",
      "<b>Sur tablette ou téléphone</b> (iPhone, iPad, Android) : la version web, plus bas."),
     ("<b>Together</b> with the Guru-600 editor (chapter {ch:editor}): both can be open at the same time.",
      "<b>Avec l'éditeur</b> Guru-600 (chapitre {ch:editor}) : les deux peuvent être ouverts en même temps.")]) +
 BOX("note", ("While its screen is shown, the FM-1 sends it over USB: on the busiest pages, its own screen may move a little more slowly. The sound is not affected.",
              "Pendant que son écran est affiché, le FM-1 l'envoie par l'USB : sur les pages les plus animées, son propre écran peut bouger un peu moins vite. Le son n'est pas touché.")) +
 H3("The web version", "La version web") +
 P2("On a tablet or a phone (iPhone, iPad, Android), with nothing to install: open <a href='https://guru-600.com/app/'>guru-600.com/app/</a>. The Prophet-600 is drawn in wire and becomes the FM-1; once all is ready, the <b>EMULATOR</b> and <b>SCREEN</b> buttons appear. Connected by USB, the FM-1 is found and read during this opening: the emulator then starts with its memory and follows it, as in the application.",
    "Sur tablette ou téléphone (iPhone, iPad, Android), sans rien installer : ouvrez <a href='https://guru-600.com/app/'>guru-600.com/app/</a>. Le Prophet-600 se dessine en fil de fer et devient le FM-1 ; une fois tout prêt, les boutons <b>EMULATOR</b> et <b>SCREEN</b> apparaissent. Branché en USB, le FM-1 est trouvé et lu pendant cette ouverture : l'émulateur démarre alors avec sa mémoire et le suit, comme dans l'application.") +
 LI([("<b>Android</b>: with Chrome; allow MIDI when asked. Chrome's menu › <b>Add to Home screen</b> makes it an app of its own, full screen.",
      "<b>Android</b> : avec Chrome ; autorisez le MIDI quand il est demandé. Menu de Chrome › <b>Ajouter à l'écran d'accueil</b> en fait une application à part, en plein écran."),
     ("<b>iPhone and iPad</b>: Safari has no MIDI. The page offers the free <b>MIDIWeb Browser</b> app, which adds it, and opens in it. Connect the FM-1 by USB-C, or with Apple's Lightning to USB 3 Camera Adapter.",
      "<b>iPhone et iPad</b> : Safari n'a pas de MIDI. La page propose l'application gratuite <b>MIDIWeb Browser</b>, qui l'ajoute, et s'ouvre dedans. Branchez le FM-1 en USB-C, ou avec l'adaptateur Lightning vers USB 3 pour appareil photo d'Apple."),
     ("A <b>double tap</b> on the screen switches from the emulator to Screen, and back. Several fingers play chords; drag a knob up or down to turn it.",
      "Un <b>double toucher</b> sur l'écran passe de l'émulateur à Screen, et inversement. Plusieurs doigts jouent des accords ; un bouton rotatif se tourne en glissant vers le haut ou le bas."),
     ("The <b>☰</b> menu: the mode, the FM-1's colour, the sound (from the FM-1 or from the device), backups and this guide.",
      "Le menu <b>☰</b> : le mode, la couleur du FM-1, le son (du FM-1 ou de l'appareil), les sauvegardes et cette notice."),
     ("Without an FM-1, the emulator plays on its own.",
      "Sans FM-1, l'émulateur joue seul.")]) +
 H3("The menus", "Les menus") +
 LI([("<b>Mode</b>: <b>Guru-600 Emulator</b>, <b>Guru-600 Screen</b>, <b>Full Screen</b> (above).",
      "<b>Mode</b> : <b>Guru-600 Emulator</b>, <b>Guru-600 Screen</b>, <b>Plein écran</b> (ci-dessus)."),
     ("<b>Backup</b> › <b>Export Backup…</b>: saves the emulator's whole memory in a file. <b>Import Backup…</b>: replaces that memory with a file's, from the application or from a FM-1; the emulator starts again (below).",
      "<b>Sauvegarde</b> › <b>Exporter une sauvegarde…</b> : enregistre toute la mémoire de l'émulateur dans un fichier. <b>Importer une sauvegarde…</b> : remplace cette mémoire par celle d'un fichier, venu de l'application ou d'un FM-1 ; l'émulateur redémarre (ci-dessous)."),
     ("<b>Audio</b> › <b>Sound from the computer</b> or <b>Sound from the FM-1</b> (above), and <b>Latency</b>: <b>20 ms (fastest)</b>: instant response, but the sound may crackle if other applications are running. <b>50 ms (safest)</b>: no crackling, a slight delay. <b>35 ms</b>: in between.",
      "<b>Audio</b> › <b>Son de l'ordinateur</b> ou <b>Son du FM-1</b> (ci-dessus), et <b>Latency</b> (latence) : <b>20 ms (fastest)</b> : réponse immédiate, mais le son peut craquer si d'autres applications sont ouvertes. <b>50 ms (safest)</b> : aucun craquement, un léger retard. <b>35 ms</b> : entre les deux."),
     ("<b>Help</b> (Aide, Hilfe…) › <b>Guru-600 User Guide</b> opens this guide in your browser, in the Mac's language; <b>Shortcuts and Gestures…</b> lists the keys and the mouse's gestures.",
      "<b>Aide</b> › <b>Notice d'utilisation du Guru-600</b> ouvre cette notice dans votre navigateur, dans la langue du Mac ; <b>Raccourcis et gestes…</b> rappelle les touches et les gestes de la souris.")]) +
 H3("Its memory", "Sa mémoire") +
 P2("The application keeps your sounds, your projects and your settings. Quit with <b>⌘ Q</b> to keep them. To back them up: <b>Backup › Export Backup…</b>. To start fresh, delete the file <b>~/Library/Application Support/Guru-600/flash.bin</b> with the application closed.",
    "L'application conserve vos sons, vos projets et vos réglages. Quittez avec <b>⌘ Q</b> pour les garder. Pour les sauvegarder : <b>Sauvegarde › Exporter une sauvegarde…</b>. Pour repartir de zéro, supprimez le fichier <b>~/Library/Application Support/Guru-600/flash.bin</b>, application fermée.") +
 H3("From the application to the FM-1, and back", "De l'application au FM-1, et inversement") +
 H4("From the application to the FM-1", "De l'application au FM-1") +
 STEPS([("In the application: <b>Backup \u203a Export Backup\u2026</b>, and choose where to save the file.",
         "Dans l'application : <b>Sauvegarde › Exporter une sauvegarde…</b>, et choisissez où enregistrer le fichier."),
        ("Connect the FM-1, open the Guru-600 editor (link on the installation page), and on its BACKUP page choose that file and click <b>RESTORE IT ON THE FM-1</b>.",
         "Branchez le FM-1, ouvrez l'éditeur Guru-600 (lien sur la page d'installation) et, sur sa page BACKUP, choisissez ce fichier et cliquez sur <b>RESTORE IT ON THE FM-1</b>.")]) +
 H4("From the FM-1 to the application", "Du FM-1 à l'application") +
 STEPS([("In the Guru-600 editor, on the BACKUP page, click <b>SAVE A BACKUP TO THIS COMPUTER</b>.",
         "Dans l'éditeur Guru-600, sur la page BACKUP, cliquez sur <b>SAVE A BACKUP TO THIS COMPUTER</b>."),
        ("In the application: <b>Backup \u203a Import Backup\u2026</b>, and choose that file. The application starts again with the FM-1's memory.",
         "Dans l'application : <b>Sauvegarde › Importer une sauvegarde…</b>, et choisissez ce fichier. L'application redémarre avec la mémoire du FM-1.")]) +
 LI([("Everything goes across: the music, the projects, the USER sounds, the P600 places, the samples and their slices, the FM6 voice bank and the settings. What the other machine held is replaced.",
      "Tout passe : la musique, les projets, les sons USER, les places P600, les échantillons et leurs découpes, la banque de voix FM6 et les réglages. Ce que contenait l'autre machine est remplacé."),
     ("The application saves the current music by itself, at most a little over a minute after your last change. To be sure of it, save it in a project before exporting (chapter {ch:song}).",
      "L'application enregistre la musique en cours d'elle-même, au plus un peu plus d'une minute après votre dernier changement. Pour en être sûr, rangez-la dans un projet avant d'exporter (chapitre {ch:song}).")]) +
 H3("With the Guru-600 editor", "Avec l'éditeur Guru-600") +
 P2("Open the application, then the Guru-600 editor (chapter {ch:editor}): the editor connects to the application as to an FM-1, and you hear everything you do in it. The Sound Sender page sends sounds to the application the same way. Their MIDI port is named <b>Guru-600</b>.",
    "Ouvrez l'application, puis l'éditeur Guru-600 (chapitre {ch:editor}) : l'éditeur se connecte à l'application comme à un FM-1, et vous entendez tout ce que vous y faites. La page d'envoi des sons envoie de même des sons à l'application. Leur port MIDI s'appelle <b>Guru-600</b>.") +
 H3("What the application cannot do", "Ce que l'application ne sait pas faire") +
 LI([("Work with the Felucca web editor: use the Guru-600 editor.",
      "Fonctionner avec l'éditeur web Felucca : utilisez l'éditeur Guru-600."),
     ("Send audio to other applications.", "Envoyer de l'audio vers d'autres applications.")]) +
 BOX("tip", ("<b>RESET GURU-600</b> (chapter {ch:reset}) also works in the application.",
             "<b>RESET GURU-600</b> (chapitre {ch:reset}) fonctionne aussi dans l'application.")))
