# 2 · Installing the Guru-600 on an FM-1
CH("install", "Installing the Guru-600 on an FM-1", "Installer le Guru-600 sur un FM-1",
 BOX("note", ("The Guru-600 has been tested on the FM-1: the sound, the sequencer, the saving and the installation work, and no fault is known to date. It replaces the official M-VAVE firmware, which you can put back at any time. Like all free software, it comes as it is, without warranty: back up your projects before installing.",
              "Le Guru-600 a été testé sur le FM-1 : le son, le séquenceur, les sauvegardes et l'installation fonctionnent, et aucun défaut n'est connu à ce jour. Il remplace le firmware officiel de M-VAVE, que vous pouvez remettre à tout moment. Comme tout logiciel libre, il est fourni tel quel, sans garantie : sauvegardez vos projets avant d'installer.")) +
 H3("What you need", "Ce qu'il vous faut") +
 LI([("The FM-1.",
      "Le FM-1."),
     ("A USB <b>data</b> cable, plugged directly into the computer.",
      "Un câble USB <b>de données</b>, branché directement sur l'ordinateur."),
     ("A Mac, a PC or a Linux computer.",
      "Un Mac, un PC ou un ordinateur Linux."),
     ("A MIDI-compatible browser: Chrome, Edge, Brave, Opera…",
      "Un navigateur compatible MIDI : Chrome, Edge, Brave, Opera…"),
     ("The Guru-600 installation page: <a href='https://guru-600.com/installer/'>guru-600.com/installer</a>.",
      "La page d'installation du Guru-600 : <a href='https://guru-600.com/installer/'>guru-600.com/installer</a>.")]) +
 H3("Installing, step by step", "Installer, pas à pas") +
 STEPS([("Switch the FM-1 on and connect it to the computer with the USB data cable.",
         "Allumez le FM-1 et branchez-le à l'ordinateur avec le câble USB de données."),
        ("Close every application that uses MIDI (music software, another browser tab with an editor).",
         "Fermez toutes les applications qui utilisent le MIDI (logiciel de musique, autre onglet avec un éditeur)."),
        ("Open the installation page and press <b>Install</b>. When the browser asks for MIDI (SysEx) access, allow it.",
         "Ouvrez la page d'installation et cliquez sur <b>Installer</b>. Quand le navigateur demande l'accès MIDI (SysEx), autorisez-le."),
        ("If the FM-1 needs several steps, the page says how many and asks to continue: accept.",
         "Si le FM-1 demande plusieurs étapes, la page indique combien et demande de continuer : acceptez."),
        ("Do not unplug the cable and do not close the page during the installation. The FM-1 restarts at the end of each step: this is normal.",
         "Ne débranchez pas le câble et ne fermez pas la page pendant l'installation. Le FM-1 redémarre à la fin de chaque étape : c'est normal."),
        ("The page says <b>Done</b>. At its first start, the Guru-600 asks TURN ON BLUETOOTH? (chapter {ch:net}).",
         "La page affiche <b>Terminé</b>. À son premier démarrage, le Guru-600 demande TURN ON BLUETOOTH? (chapitre {ch:net}).")]) +
 H3("One, two or three steps", "Une, deux ou trois étapes") +
 P2("The page reads what the FM-1 runs and does only the steps it needs. Each step has its own progress bar, and the text above it says where you are (Step 1 of 3, Step 2 of 3…).",
    "La page lit ce que fait tourner le FM-1 et ne fait que les étapes nécessaires. Chaque étape a sa barre de progression, et le texte au-dessus indique où vous en êtes (Étape 1 sur 3, Étape 2 sur 3…).") +
 table([("The FM-1 runs", "Le FM-1 fait tourner"), ("Steps", "Étapes")], [
   [("The official M-VAVE firmware, Felucca, or a Guru-600 before 1.6.1", "Le firmware officiel de M-VAVE, Felucca, ou un Guru-600 antérieur à la 1.6.1"), ("3: a bridge version (1.6.1), m-bootloader, then the Guru-600 itself. About five minutes.", "3 : une version passerelle (1.6.1), m-bootloader, puis le Guru-600 lui-même. Environ cinq minutes.")],
   [("The bridge version 1.6.1", "La version passerelle 1.6.1"), ("2: m-bootloader, then the Guru-600.", "2 : m-bootloader, puis le Guru-600.")],
   [("The Guru-600 1.7 or later", "Le Guru-600 1.7 ou plus récent"), ("1: the Guru-600.", "1 : le Guru-600.")]]) +
 LI([("The bridge version is needed because the Guru-600 1.7 is larger: the firmware in place must first learn to accept it.",
      "La version passerelle est nécessaire parce que le Guru-600 1.7 est plus grand : le firmware en place doit d'abord apprendre à l'accepter."),
     ("Your music, projects, sounds and settings go through every step.",
      "Votre musique, vos projets, vos sons et vos réglages traversent toutes les étapes."),
     ("<b>Interrupted?</b> Replug the cable and press Install again, in the same browser: the page resumes at the step that was stopped.",
      "<b>Interrompu ?</b> Rebranchez le câble et cliquez de nouveau sur Installer, dans le même navigateur : la page reprend à l'étape qui s'était arrêtée.")]) +
 H3("m-bootloader", "m-bootloader") +
 P2("m-bootloader, by Julius Vitkauskas, is installed with the Guru-600, in the second step. It replaces the FM-1's own start-up program and stays through every later update of the Guru-600. It gives the FM-1 a way out, even when a firmware no longer starts:",
    "m-bootloader, de Julius Vitkauskas, s'installe avec le Guru-600, à la deuxième étape. Il remplace le programme de démarrage du FM-1 et reste en place lors de toutes les mises à jour suivantes du Guru-600. Il donne au FM-1 une porte de sortie, même quand un firmware ne démarre plus :") +
 LI([("hold <b>PLAY</b> while switching on: a recovery menu;", "maintenez <b>PLAY</b> en allumant : un menu de secours ;"),
     ("hold <b>REC</b> while switching on: update mode, to install a firmware again even when none starts.",
      "maintenez <b>REC</b> en allumant : le mode mise à jour, pour réinstaller un firmware même quand aucun ne démarre.")]) +
 P2("Switched on normally, the FM-1 starts the Guru-600 as before: m-bootloader is invisible.",
    "Allumé normalement, le FM-1 démarre le Guru-600 comme avant : m-bootloader est invisible.") +
 H3("If the installation stops", "Si l'installation s'arrête") +
 table([("The page says", "La page affiche"), ("What to do", "Que faire")], [
   [("This browser cannot do it.", "Ce navigateur ne peut pas le faire."), ("Open the page in a MIDI-compatible browser: Chrome, Edge, Brave, Opera…", "Ouvrez la page dans un navigateur compatible MIDI : Chrome, Edge, Brave, Opera…")],
   [("MIDI (SysEx) access was not allowed.", "L'accès MIDI (SysEx) n'a pas été autorisé."), ("Click the icon to the left of the address bar, allow MIDI for the site, then press Install again.", "Cliquez sur l'icône à gauche de la barre d'adresse, autorisez le MIDI pour le site, puis cliquez de nouveau sur Installer.")],
   [("FM-1 not found.", "FM-1 introuvable."), ("Check the cable (a data cable), switch the FM-1 on, close the other applications that use MIDI, and press Install again.", "Vérifiez le câble (un câble de données), allumez le FM-1, fermez les autres applications qui utilisent le MIDI, puis cliquez de nouveau sur Installer.")],
   [("The connected device is not an FM-1.", "L'appareil branché n'est pas un FM-1."), ("Unplug the other MIDI devices and try again.", "Débranchez les autres appareils MIDI et recommencez.")],
   [("The USB connection was lost. / Stopped.", "La connexion USB a été perdue. / Arrêté."), ("Replug the cable and press Install again.", "Rebranchez le câble et cliquez de nouveau sur Installer.")],
   [("The FM-1 in update mode was not found.", "Le FM-1 en mode mise à jour est introuvable."), ("Replug the USB cable and press Install again.", "Rebranchez le câble USB et cliquez de nouveau sur Installer.")],
   [("The FM-1 did not come back.", "Le FM-1 n'est pas revenu."), ("Switch it off and on again.", "Éteignez-le puis rallumez-le.")],
   [("The file to install is damaged.", "Le fichier à installer est endommagé."), ("Reload the page and start again.", "Rechargez la page et recommencez.")],
   [("m-bootloader could not be installed: nothing was written.", "m-bootloader n'a pas pu être installé : rien n'a été écrit."), ("The FM-1 is unchanged. Press Install again: the page resumes at that step.", "Le FM-1 n'a pas changé. Cliquez de nouveau sur Installer : la page reprend à cette étape.")],
   [("Nothing was done.", "Rien n'a été fait."), ("You declined the steps: the FM-1 is unchanged. Press Install again when you are ready.", "Vous avez refusé les étapes : le FM-1 n'a pas changé. Cliquez de nouveau sur Installer quand vous êtes prêt.")]]) +
 P2("From the official firmware, Felucca or another version of the Guru-600, the installation is direct, in one to three steps. Only a firmware from another author, which the page would not recognise, needs the official M-VAVE firmware put back first (with M-VAVE's updater).",
    "Depuis le firmware officiel, Felucca ou une autre version du Guru-600, l'installation est directe, en une à trois étapes. Seul un firmware d'un autre auteur, que la page ne reconnaîtrait pas, demande de remettre d'abord le firmware officiel de M-VAVE (avec son outil de mise à jour).") +
 P2("If the FM-1 no longer starts and the computer sees a USB device named <b>WL80UBOOT</b>: try another USB data cable, close the other applications that use MIDI and run the installation again. If the FM-1 stays in this mode, recover it with the FM-1 Transporter (link on the installation page).",
    "Si le FM-1 ne démarre plus et que l'ordinateur voit un périphérique USB nommé <b>WL80UBOOT</b> : essayez un autre câble USB de données, fermez les autres applications qui utilisent le MIDI et relancez l'installation. Si le FM-1 reste dans ce mode, récupérez-le avec le FM-1 Transporter (lien sur la page d'installation).") +
 H3("Updating the Guru-600", "Mettre à jour le Guru-600") +
 P2("A new version installs the same way, from the installation page. First back up with the BACKUP page of the Guru-600 editor (chapter {ch:editor}).",
    "Une nouvelle version s'installe de la même façon, depuis la page d'installation. Sauvegardez d'abord avec la page BACKUP de l'éditeur Guru-600 (chapitre {ch:editor}).") +
 P2("The simplest way: open the Guru-600 editor with the FM-1 connected. When a newer Guru-600 is out, the editor says so and offers <b>Back up</b>, then <b>Install</b>: the update is written right there, with a progress bar that follows the one on the FM-1's screen. Do not unplug the FM-1 until it has restarted. Your sounds, projects and settings stay.",
    "Le plus simple : ouvrez l'éditeur Guru-600, FM-1 branché. Quand une nouvelle version du Guru-600 est sortie, l'éditeur le signale et propose <b>Sauvegarder</b>, puis <b>Installer</b> : la mise à jour s'écrit sur place, avec une barre de progression qui suit celle de l'écran du FM-1. Ne débranchez pas le FM-1 avant qu'il ait redémarré. Vos sons, projets et réglages restent en place.") +
 H3("Switching to another firmware, then coming back", "Passer à un autre firmware, puis revenir") +
 STEPS([("In the Guru-600 editor (link on the installation page), on the BACKUP page, click <b>SAVE A BACKUP TO THIS COMPUTER</b>: a file is saved to the computer.",
         "Dans l'éditeur Guru-600 (lien sur la page d'installation), sur la page BACKUP, cliquez sur <b>SAVE A BACKUP TO THIS COMPUTER</b> : un fichier est enregistré sur l'ordinateur."),
        ("Install the other firmware with its own tool. For the official M-VAVE firmware: M-VAVE's updater, on M-VAVE's site.",
         "Installez l'autre firmware avec son propre outil. Pour le firmware officiel : l'outil de mise à jour de M-VAVE, sur le site de M-VAVE."),
        ("The official M-VAVE firmware also puts back M-VAVE's own start-up program: m-bootloader leaves with the Guru-600, and the FM-1 is exactly as it came out of the box.",
         "Le firmware officiel de M-VAVE remet aussi le programme de démarrage de M-VAVE : m-bootloader part avec le Guru-600, et le FM-1 redevient exactement tel qu'il sortait de sa boîte."),
        ("To come back, install the Guru-600 from the installation page (in three steps, as on a new FM-1), then in the Guru-600 editor, on the BACKUP page, choose the file and click <b>RESTORE IT ON THE FM-1</b>.",
         "Pour revenir, installez le Guru-600 depuis la page d'installation (en trois étapes, comme sur un FM-1 neuf), puis, dans l'éditeur Guru-600, sur la page BACKUP, choisissez le fichier et cliquez sur <b>RESTORE IT ON THE FM-1</b>.")]) +
 P2("The FM-1 comes back exactly as you left it: the current music, the projects, the USER sounds, the P600 sounds kept in the places, the samples and their slices, the FM6 voice bank and the settings.",
    "Le FM-1 revient exactement tel que vous l'aviez laissé : la musique en cours, les projets, les sons USER, les sons P600 rangés dans les places, les échantillons et leurs découpes, la banque de voix FM6 et les réglages.") +
 felucca("Installation", "The Felucca installation guide also explains the Transporter and the recovery tools.",
         "Le guide d'installation de Felucca explique aussi le Transporter et les outils de récupération."))
