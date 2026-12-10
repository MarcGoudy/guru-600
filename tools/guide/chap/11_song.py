# 06 · SONG (Guru-600 1.8): the four lists of the song
CH("song", "SONG: the lists of the song", "MORCEAU : les listes du morceau",
 P2("Since 1.8, a song is made of <b>four lists</b>, one per track. Each list has 16 entries, A to P; an entry plays a pattern "
    "of the pool (01 to 126, shared by the eight projects), a rest, or nothing, 1 to 16 times, or chains into the next entry. "
    "The FM-1's GLO › SONG page shows the same lists (its user guide, chapter on patterns and songs).",
    "Depuis la 1.8, un morceau est fait de <b>quatre listes</b>, une par piste. Chaque liste a 16 entrées, de A à P ; une entrée "
    "joue un pattern de la réserve (01 à 126, commune aux huit projets), un silence ou rien, de 1 à 16 fois, ou s'enchaîne avec "
    "l'entrée suivante. La page GLO › SONG du FM-1 montre les mêmes listes (sa notice, chapitre sur les patterns et les morceaux).") +
 SHOT("song", "The SONG page.", "La page MORCEAU.") +
 H3("LISTS", "LISTES", EDC["song"]) +
 LI([("A row per track, its color; a column per entry, A to P. A cell shows its pattern's number, REST, or nothing; under it, its repeats; a small bar to its right when it chains into the next entry.",
      "Une ligne par piste, à sa couleur ; une colonne par entrée, de A à P. Une case montre le numéro de son pattern, REST ou rien ; dessous, ses répétitions ; un petit trait à sa droite quand elle s'enchaîne avec l'entrée suivante."),
     ("The filled cell is the entry the track is on. An outlined one waits to come in (a switch asked for while playing).",
      "La case pleine est l'entrée où se trouve la piste. Une case entourée attend son tour (une bascule demandée pendant le jeu)."),
     ("<b>Click</b> an entry to choose it (yellow outline); <b>double-click</b> it to send the track there: at once when the FM-1 is stopped, at the moment set on the FM-1's GLO › LAUNCH page while it plays.",
      "<b>Cliquez</b> une entrée pour la choisir (contour jaune) ; <b>double-cliquez</b> pour y envoyer la piste : tout de suite quand le FM-1 est arrêté, au moment réglé sur sa page GLO › LAUNCH pendant le jeu.")]) +
 H3("SONG", "MORCEAU", EDC["song"]) +
 CTL([("OFF, ON, ONCE", "OFF: each track loops its entry. ON: each track moves to its next entry once its repeats are played, and starts its list again after the last. ONCE: each list is played once from its first entry, then the FM-1 stops.",
       "OFF : chaque piste boucle son entrée. ON : chaque piste passe à l'entrée suivante une fois ses répétitions jouées, et reprend sa liste après la dernière. ONCE : chaque liste est jouée une fois depuis sa première entrée, puis le FM-1 s'arrête."),
      ("The pattern list", "What the chosen entry plays: EMPTY, REST, or one of the patterns of the pool.", "Ce que joue l'entrée choisie : EMPTY (vide), REST (silence) ou l'un des patterns de la réserve."),
      ("◀ 1× ▶", "Its repeats, 1× to 16×; below 1×, CHAIN joins it to the next entry.", "Ses répétitions, de 1× à 16× ; sous 1×, CHAIN la relie à l'entrée suivante."),
      ("GO HERE", "Sends the track to the chosen entry (as a double-click).", "Envoie la piste sur l'entrée choisie (comme un double-clic)."),
      ("NEW", "Puts a new empty pattern on the entry.", "Pose un nouveau pattern vide sur l'entrée."),
      ("COPY", "Puts a copy of the entry's pattern on it, to change without touching the original.", "Pose sur l'entrée une copie de son pattern, à modifier sans toucher à l'original."),
      ("CLEAR", "Empties the entry, after a confirmation; its pattern goes too when no other entry uses it.", "Vide l'entrée, après confirmation ; son pattern part aussi quand aucune autre entrée ne l'utilise.")]) +
 H3("Step by step: your first song", "Pas à pas : votre premier morceau", EDC["song"]) +
 STEPS([("Stop the FM-1. At the top right, choose the track with the buttons 1 to 4.",
         "Arrêtez le FM-1. En haut à droite, choisissez la piste avec les boutons 1 à 4."),
        ("Click an empty entry on the track's row, then <b>NEW</b>: a new empty pattern takes the entry, with its number. If the entry does not fill, the track is not on it yet: <b>GO HERE</b>, or double-click it.",
         "Cliquez sur une entrée vide de la ligne de la piste, puis sur <b>NEW</b> : un nouveau pattern vide prend l'entrée, avec son numéro. Si l'entrée ne devient pas pleine, la piste n'y est pas encore : <b>GO HERE</b>, ou double-cliquez dessus."),
        ("<b>SEQUENCER</b> tab: its title says PATTERN ▶ and the number. Click in the grid to put the notes (chapter {ch:seq}).",
         "Onglet <b>SÉQUENCEUR</b> : son titre indique PATTERN ▶ et le numéro. Cliquez dans la grille pour poser les notes (chapitre {ch:seq})."),
        ("<b>STOP</b> at the top: the FM-1 keeps the pattern in its pool.",
         "<b>STOP</b> en haut : le FM-1 range le pattern dans sa réserve."),
        ("Back on <b>SONG</b>, the next entry: NEW for another pattern, COPY to start from the entry's, or a pattern of the list to play it again; ◀ and ▶ for its repeats.",
         "De retour sur <b>MORCEAU</b>, l'entrée suivante : NEW pour un autre pattern, COPY pour partir de celui de l'entrée, ou un pattern de la liste pour le rejouer ; ◀ et ▶ pour ses répétitions."),
        ("<b>ON</b>, then ▶ at the top: each track goes through its list. To keep the song: PROJECTS, SAVE on a slot, A to H (chapter {ch:projects}).",
         "<b>ON</b>, puis ▶ en haut : chaque piste parcourt sa liste. Pour garder le morceau : PROJETS, ENREGISTRER sur un emplacement, de A à H (chapitre {ch:projects}).")]) +
 QA([("Stop the FM-1 to do this.", "Arrêtez le FM-1 pour faire cela.",
      "NEW, COPY and CLEAR need the FM-1 stopped.", "NEW, COPY et CLEAR demandent que le FM-1 soit arrêté."),
     ("Patterns full: clear some first.", "Patterns pleins : videz-en d'abord.",
      "The pool is full: its 126 patterns are in use, or they are so full of notes that fewer fit (64 at least). CLEAR the entries you no longer need.", "La réserve est pleine : ses 126 patterns sont utilisés, ou ils sont si chargés en notes que moins y tiennent (64 au moins). Videz (CLEAR) les entrées dont vous n'avez plus besoin."),
     ("Update the FM-1 to Guru-600 1.8 for the lists.", "Mettez le FM-1 à jour en Guru-600 1.8 pour les listes.",
      "The FM-1 runs an earlier version, without the lists: install 1.8.", "Le FM-1 a une version précédente, sans les listes : installez la 1.8."),
     ("Is the song kept?", "Le morceau est-il gardé ?",
      "Yes: the patterns stay in the pool, the lists with the music of the moment, in a project when you save one (PROJECTS) and in a backup (BACKUP).",
      "Oui : les patterns restent dans la réserve, les listes avec la musique du moment, dans un projet quand vous en enregistrez un (PROJECTS) et dans une sauvegarde (BACKUP).")]))
