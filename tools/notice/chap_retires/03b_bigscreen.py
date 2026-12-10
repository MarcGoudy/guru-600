# 3b · Guru-600 Screen: the FM-1's screen, large, on a computer (1.6.0)
CH("bigscreen", "Guru-600 Screen: the screen, large", "Guru-600 Screen : l'écran en grand",
 '<div class="split">' + shot("img/screen_app.png", "Guru-600 Screen on a Mac: the HOME page.", "Guru-600 Screen sur Mac : la page HOME.", 260) + '<div>' +
 P2("Guru-600 Screen shows the FM-1's screen on a computer, large and sharp, exactly as the Guru-600 draws it: every page, every animation, in its own colours. "
    "Make the window larger or go full screen: the picture follows. The FM-1 stays in your hands: you play it and set it as usual.",
    "Guru-600 Screen affiche l'écran du FM-1 sur un ordinateur, en grand et net, exactement tel que le Guru-600 le dessine : chaque page, chaque animation, dans ses propres couleurs. "
    "Agrandissez la fenêtre ou passez en plein écran : l'image suit. Le FM-1 reste entre vos mains : vous le jouez et le réglez comme d'habitude.") +
 '</div></div>' +
 STEPS([("Install the Guru-600 <b>1.6.0</b> or later on the FM-1 (chapter {ch:install}).",
         "Installez le Guru-600 <b>1.6.0</b> ou plus récent sur le FM-1 (chapitre {ch:install})."),
        ("Install Guru-600 Screen, from guru-600.com. <b>Mac</b> (Apple silicon or Intel, macOS 10.13 or later): open <b>Guru-600-Screen-Installer-Mac.dmg</b>, then click ▶ in its window. <b>Windows</b>: unzip <b>Guru-600-Screen-Windows.zip</b>.",
         "Installez Guru-600 Screen, depuis guru-600.com. <b>Mac</b> (Apple silicon ou Intel, macOS 10.13 ou plus récent) : ouvrez <b>Guru-600-Screen-Installer-Mac.dmg</b>, puis cliquez sur ▶ dans sa fenêtre. <b>Windows</b> : décompressez <b>Guru-600-Screen-Windows.zip</b>."),
        ("Connect the FM-1 by USB, with a data cable, and open Guru-600 Screen: the screen shows within a second. There is nothing to set.",
         "Branchez le FM-1 en USB, avec un câble de données, et ouvrez Guru-600 Screen : l'écran s'affiche en moins d'une seconde. Il n'y a rien à régler.")]) +
 LI([("<b>In the browser</b>, with nothing to install: <a href='https://guru-600.com/screen/'>guru-600.com/screen/</a>, with Chrome or Edge, on an Android or Windows tablet or on any computer. Tap <b>CONNECT THE FM-1</b>, then allow MIDI; tap the screen for full screen.",
      "<b>Dans le navigateur</b>, sans rien installer : <a href='https://guru-600.com/screen/'>guru-600.com/screen/</a>, avec Chrome ou Edge, sur une tablette Android ou Windows ou sur n'importe quel ordinateur. Touchez <b>CONNECTER LE FM-1</b>, puis autorisez le MIDI ; touchez l'écran pour le plein écran."),
     ("<b>Its icon</b>, in the Dock, takes the colour of the screen's palette (MENU › DISPLAY › COLOR), and changes with it.",
      "<b>Son icône</b>, dans le Dock, prend la couleur de la palette de l'écran (MENU › DISPLAY › COLOR), et en change avec elle."),
     ("<b>Exact colours</b>: what moves is sent line by line, as it is; once the screen is still, the whole picture is sent again, so that the last one is always exact.",
      "<b>Couleurs exactes</b> : ce qui bouge est envoyé ligne par ligne, tel quel ; une fois l'écran immobile, l'image entière est renvoyée, pour que la dernière soit toujours exacte."),
     ("<b>Together</b> with the Guru-600 editor (chapter {ch:editor}): both can be open at the same time on a Mac.",
      "<b>Avec l'éditeur</b> Guru-600 (chapitre {ch:editor}) : les deux peuvent être ouverts en même temps sur un Mac.")]) +
 BOX("note", ("While Guru-600 Screen shows it, the FM-1 sends its screen over USB: on the busiest pages, its own screen may move a little more slowly. The sound is not affected. Close Guru-600 Screen, and the FM-1 is as before.",
              "Pendant que Guru-600 Screen l'affiche, le FM-1 envoie son écran par l'USB : sur les pages les plus animées, son propre écran peut bouger un peu moins vite. Le son n'est pas touché. Fermez Guru-600 Screen : le FM-1 redevient comme avant.")) +
 BOX("warn", ("On <b>Windows</b>, only one program at a time can open the FM-1's MIDI port. If the screen does not show, close the others (the editor in the browser, music software), then start Guru-600 Screen again. Windows may say «&nbsp;Windows protected your PC&nbsp;»: the application is free and not signed; click <b>More info</b>, then <b>Run anyway</b>.",
              "Sous <b>Windows</b>, un seul programme à la fois peut ouvrir le port MIDI du FM-1. Si l'écran ne s'affiche pas, fermez les autres (l'éditeur dans le navigateur, un logiciel de musique), puis relancez Guru-600 Screen. Windows peut afficher « Windows a protégé votre ordinateur » : l'application est gratuite et n'est pas signée ; cliquez sur <b>Informations complémentaires</b>, puis <b>Exécuter quand même</b>.")))
