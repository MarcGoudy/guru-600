# 24 · Projects, phrases, patterns and songs (Guru-600 1.8: the lists)
CH("song", "Projects, patterns and songs", "Projets, patterns et morceaux",
 H3("Track, pattern, song, project: four words", "Piste, pattern, morceau, projet : quatre mots") +
 P2("Four words come back all through this chapter and in the editor. They fit inside each other: each track plays patterns, the patterns of the four tracks in their order make a song, and a project keeps a song.",
    "Quatre mots reviennent dans tout ce chapitre et dans l'éditeur. Ils s'emboîtent : chaque piste joue des patterns, les patterns des quatre pistes, dans leur ordre, forment un morceau, et un projet garde un morceau.") +
 LI([("<b>A pattern</b> is a loop of notes for one track: up to 64 steps, with their LEN, DIV, SWING, GATE and QUANTIZE, and their automation. You write it on the FM-1's SEQ page, or on the editor's SEQUENCER page. The FM-1 keeps up to <b>126 patterns</b>, numbered 01 to 126, in a pool shared by the eight projects.",
      "<b>Un pattern</b> est une boucle de notes pour une piste : jusqu'à 64 pas, avec leurs réglages LEN, DIV, SWING, GATE et QUANTIZE, et leur automation. Vous l'écrivez sur la page SEQ du FM-1, ou sur la page SÉQUENCEUR de l'éditeur. Le FM-1 garde jusqu'à <b>126 patterns</b>, numérotés de 01 à 126, dans une réserve commune aux huit projets."),
     ("<b>A track</b> is one of the FM-1's four instruments, played together: each has its sound, and plays one pattern at a time. ALGORITHM chooses the track you work on; its number is at the top left of the screen.",
      "<b>Une piste</b> est l'un des quatre instruments du FM-1, qui jouent ensemble : chacune a son son, et joue un pattern à la fois. ALGORITHM choisit la piste sur laquelle vous travaillez ; son numéro est en haut à gauche de l'écran."),
     ("<b>The song</b> is the order in which the patterns follow each other. Each of the four tracks has a list of 16 entries, A to P; each entry names a pattern by its number and plays it 1 to 16 times. It is the SONG page, on the FM-1 (GLO) and in the editor.",
      "<b>Le morceau</b> est l'ordre dans lequel les patterns se suivent. Chacune des quatre pistes a une liste de 16 entrées, de A à P ; chaque entrée désigne un pattern par son numéro et le joue de 1 à 16 fois. C'est la page SONG du FM-1 (GLO) et la page MORCEAU de l'éditeur."),
     ("<b>A project</b> is a song kept whole: its lists, the four sounds, the tempo, the mix and the effects. The FM-1 has <b>eight project slots, A to H</b>: SAVE › PROJECT on the FM-1, the PROJECTS page in the editor.",
      "<b>Un projet</b> est un morceau gardé en entier : ses listes, les quatre sons, le tempo, le mixage et les effets. Le FM-1 a <b>huit emplacements de projet, de A à H</b> : SAVE › PROJECT sur le FM-1, la page PROJETS dans l'éditeur.")]) +
 BOX("tip", ("Think of a word processor: the song is the document open on the screen, the only one you play and change; the projects are eight files kept on the disk. You save the song into a project, and loading a project brings its song back.",
             "Pensez à un traitement de texte : le morceau est le document ouvert à l'écran, le seul que vous jouez et modifiez ; les projets sont huit fichiers rangés sur le disque. Vous enregistrez le morceau dans un projet, et charger un projet fait revenir son morceau.")) +
 BOX("note", ("An entry <b>names</b> a pattern, it does not hold it. The same pattern can come back in several entries, a chorus for example: change it once, and it changes everywhere it comes back.",
              "Une entrée <b>désigne</b> un pattern, elle ne le contient pas. Le même pattern peut revenir dans plusieurs entrées, un refrain par exemple : modifiez-le une fois, il change partout où il revient.")) +
 H3("On the FM-1, step by step: your first song", "Sur le FM-1, pas à pas : votre premier morceau") +
 P2("The sequencer stopped (PLAY lit off). Each step says which button to press or which knob to turn.",
    "Séquenceur arrêté (PLAY éteint). Chaque étape dit quel bouton presser ou quel bouton rotatif tourner.") +
 STEPS([("<b>Choose the track</b>: turn <b>ALGORITHM</b> until its number, at the top left of the screen, is the one you want (1 to 4).",
         "<b>Choisissez la piste</b> : tournez <b>ALGORITHM</b> jusqu'à ce que son numéro, en haut à gauche de l'écran, soit le bon (1 à 4)."),
        ("<b>Open the song</b>: press <b>GLO</b>. The SONG page shows the four tracks in rows and their entries A, B, C… in columns.",
         "<b>Ouvrez le morceau</b> : appuyez sur <b>GLO</b>. La page SONG montre les quatre pistes en lignes et leurs entrées A, B, C… en colonnes."),
        ("<b>Make a new pattern</b>: <b>KNOB 1</b> on entry A, <b>KNOB 2</b> on NEW, then <b>OCT+</b>. Entry A now holds a new, empty pattern, with its number.",
         "<b>Créez un pattern</b> : <b>KNOB 1</b> sur l'entrée A, <b>KNOB 2</b> sur NEW, puis <b>OCT+</b>. L'entrée A contient maintenant un nouveau pattern vide, avec son numéro."),
        ("<b>Put the track on it</b>: <b>OCT+</b> again, with nothing chosen on KNOB 2. The track's cell in column A fills: it is the entry the track plays, and the pattern you are about to write.",
         "<b>Placez la piste dessus</b> : de nouveau <b>OCT+</b>, sans rien choisir sur KNOB 2. La case de la piste dans la colonne A se remplit : c'est l'entrée que joue la piste, et le pattern que vous allez écrire."),
        ("<b>Write the pattern</b>: press <b>SEQ</b>, then <b>REC</b> (KEYS WRITE STEPS). Each note or chord you play fills a step and the cursor moves on. <b>REC</b> again to finish. Hold <b>SEQ</b> and turn KNOB 1 (LEN) to set how many steps it has.",
         "<b>Écrivez le pattern</b> : appuyez sur <b>SEQ</b>, puis sur <b>REC</b> (KEYS WRITE STEPS). Chaque note ou accord joué remplit un pas et le curseur avance. <b>REC</b> de nouveau pour finir. Maintenez <b>SEQ</b> et tournez KNOB 1 (LEN) pour régler son nombre de pas."),
        ("<b>Add the next part</b>: back on <b>GLO</b>, <b>KNOB 1</b> on entry B, then on KNOB 2: NEW for another pattern, COPY to start from A's (for a variation), or a number to play a pattern again. <b>OCT+</b> to put it there. <b>KNOB 3</b> sets how many times the entry plays (1X to 16X).",
         "<b>Ajoutez la partie suivante</b> : de retour sur <b>GLO</b>, <b>KNOB 1</b> sur l'entrée B, puis sur KNOB 2 : NEW pour un autre pattern, COPY pour partir de celui de A (une variation), ou un numéro pour rejouer un pattern. <b>OCT+</b> pour le poser. <b>KNOB 3</b> règle le nombre de passages de l'entrée (1X à 16X)."),
        ("<b>Write it</b>: <b>OCT+</b> with nothing chosen sends the track to entry B; <b>SEQ</b> to write it, as in step 5.",
         "<b>Écrivez-la</b> : <b>OCT+</b> sans choix envoie la piste sur l'entrée B ; <b>SEQ</b> pour l'écrire, comme à l'étape 5."),
        ("<b>The other tracks</b>: turn ALGORITHM to the next track and do the same, from step 2. Each track has its own list: a bass can change every 4 bars under a beat that never changes.",
         "<b>Les autres pistes</b> : tournez ALGORITHM vers la piste suivante et faites de même, depuis l'étape 2. Chaque piste a sa propre liste : une basse peut changer toutes les 4 mesures sous un rythme qui ne change jamais."),
        ("<b>Play the song</b>: on <b>GLO</b>, <b>KNOB 4</b> on ON, then <b>PLAY</b>. Each track goes through its list; the filled cells show where each one is.",
         "<b>Jouez le morceau</b> : sur <b>GLO</b>, <b>KNOB 4</b> sur ON, puis <b>PLAY</b>. Chaque piste parcourt sa liste ; les cases pleines montrent où en est chacune."),
        ("<b>Keep it</b>: stop (PLAY), press <b>SAVE</b> until the PROJECT page, <b>KNOB 1</b> on a slot (A to H), <b>KNOB 4</b> on SAVE, then <b>OCT+</b>: the NAME screen. <b>OCT+</b> again: SAVED.",
         "<b>Gardez-le</b> : arrêtez (PLAY), appuyez sur <b>SAVE</b> jusqu'à la page PROJECT, <b>KNOB 1</b> sur un emplacement (A à H), <b>KNOB 4</b> sur SAVE, puis <b>OCT+</b> : l'écran NAME. De nouveau <b>OCT+</b> : SAVED.")]) +
 LI([("<b>Which pattern am I writing?</b> On GLO, the filled cell of the track's row: the number in it is the pattern that SEQ shows and that your notes change.",
      "<b>Quel pattern suis-je en train d'écrire ?</b> Sur GLO, la case pleine de la ligne de la piste : le numéro qu'elle porte est le pattern que SEQ affiche et que vos notes modifient."),
     ("<b>A pattern used in several entries</b> changes everywhere at once when you change it. For a variation, put a COPY in the entry first.",
      "<b>Un pattern utilisé dans plusieurs entrées</b> change partout à la fois quand vous le modifiez. Pour une variation, posez d'abord une COPY dans l'entrée."),
     ("<b>Nothing to save for the patterns</b>: the FM-1 keeps them by itself at STOP and with the automatic save. Only the song as a whole, in a project, needs SAVE.",
      "<b>Rien à enregistrer pour les patterns</b> : le FM-1 les garde tout seul au STOP et par la sauvegarde automatique. Seul le morceau entier, dans un projet, demande SAVE.")]) +
 H3("In the editor, step by step", "Dans l'éditeur, pas à pas") +
 STEPS([("Stop the FM-1. At the top right, choose the track with the buttons 1 to 4.",
         "Arrêtez le FM-1. En haut à droite, choisissez la piste avec les boutons 1 à 4."),
        ("<b>SONG</b> tab: click an empty entry on the track's row, then <b>NEW</b>. A new empty pattern takes the entry, with its number. If the entry does not fill, the track is not on it yet: click <b>GO HERE</b>, or double-click the entry.",
         "Onglet <b>MORCEAU</b> : cliquez sur une case vide de la ligne de la piste, puis sur <b>NEW</b>. Un nouveau pattern vide prend la case, avec son numéro. Si la case ne devient pas pleine, la piste n'y est pas encore : cliquez sur <b>GO HERE</b>, ou double-cliquez sur la case."),
        ("<b>SEQUENCER</b> tab: its title says which pattern you write, <b>PATTERN ▶ 12</b>, the number in the track's colour. Click in the grid to put the notes: each click puts a note at that pitch on that step, up to 4 notes a step. LEN, at the top, sets the number of steps.",
         "Onglet <b>SÉQUENCEUR</b> : son titre indique le pattern que vous écrivez, <b>PATTERN ▶ 12</b>, le numéro dans la couleur de la piste. Cliquez dans la grille pour poser les notes : chaque clic met une note à cette hauteur sur ce pas, jusqu'à 4 notes par pas. En haut, LONG. règle le nombre de pas."),
        ("<b>STOP</b>, at the top: the FM-1 keeps the pattern in its pool. There is nothing else to do.",
         "<b>STOP</b>, en haut : le FM-1 range le pattern dans sa réserve. Il n'y a rien d'autre à faire."),
        ("To build the song, go back to <b>SONG</b> and fill the next entries: NEW for another pattern, COPY to start from the entry's pattern, or a pattern of the list to play it again; ◀ and ▶ set the repeats. Then <b>ON</b> and PLAY: each track goes through its list.",
         "Pour construire le morceau, revenez sur <b>MORCEAU</b> et remplissez les cases suivantes : NEW pour un autre pattern, COPY pour partir du pattern de la case, ou un pattern de la liste pour le rejouer ; ◀ et ▶ règlent les répétitions. Puis <b>ON</b> et PLAY : chaque piste parcourt sa liste."),
        ("To keep the song, <b>PROJECTS</b> tab: <b>SAVE</b> on a slot, A to H.",
         "Pour garder le morceau, onglet <b>PROJETS</b> : <b>ENREGISTRER</b> sur un emplacement, de A à H.")]) +
 LI([("<b>Another pattern for the track</b>: click the SEQUENCER title (PATTERN ▶ 12) and choose in the list a pattern of the pool, or NEW PATTERN. The entry the track is on takes it, on the SONG page too; the pattern it held stays in the pool.",
      "<b>Un autre pattern pour la piste</b> : cliquez sur le titre de SÉQUENCEUR (PATTERN ▶ 12) et choisissez dans la liste un pattern de la réserve, ou NOUVEAU PATTERN. La case où se trouve la piste le prend, sur la page MORCEAU aussi ; le pattern qu'elle contenait reste dans la réserve."),
     ("<b>A shortcut</b>: a track on an empty entry, write on SEQUENCER at once; at STOP, the FM-1 gives the new pattern the first free number.",
      "<b>Un raccourci</b> : si la piste est sur une case vide, écrivez tout de suite sur SÉQUENCEUR ; au STOP, le FM-1 donne au nouveau pattern le premier numéro libre."),
     ("TRANSPOSE, at the top of SEQUENCER, belongs to the track, not to the pattern: it stays as it is when the track changes pattern.",
      "TRANSPOS., en haut de SÉQUENCEUR, appartient à la piste et non au pattern : il reste le même quand la piste change de pattern.")]) +
 H3("Where is what", "Où trouver quoi") +
 table([("To", "Pour"), ("On the FM-1", "Sur le FM-1"), ("In the editor", "Dans l'éditeur")], [
   [("choose the track", "choisir la piste"), "ALGORITHM", ("the buttons 1 to 4, top right", "les boutons 1 à 4, en haut à droite")],
   [("write a pattern", "écrire un pattern"), "SEQ (REC)", ("SEQUENCER (PATTERN ▶ 12)", "SÉQUENCEUR (PATTERN ▶ 12)")],
   [("place the patterns: the song", "placer les patterns : le morceau"), "GLO › SONG", ("SONG", "MORCEAU")],
   [("play the song", "jouer le morceau"), "GLO › SONG: KNOB 4 ON, PLAY", ("SONG: ON, then ▶ at the top", "MORCEAU : ON, puis ▶ en haut")],
   [("save or load a project", "enregistrer ou charger un projet"), "SAVE › PROJECT", ("PROJECTS", "PROJETS")]]) +
 H3("Projects: everything at once", "Projets : tout à la fois") +
 page("vce", "shots/pg_save5.png", "SAVE › PROJECT", "SAVE › PROJECT", "Eight project slots, A to H. A project holds the four tracks: their sounds, sequences, automation, mix, effects, scales, arpeggiators, their lists and their chord follow. The patterns themselves are kept in the pool, shared by the eight projects (below).",
      "Huit emplacements de projet, de A à H. Un projet contient les quatre pistes : leurs sons, séquences, automations, mixage, effets, gammes, arpégiateurs, leurs listes et leur chord follow. Les patterns, eux, sont rangés dans la réserve, commune aux huit projets (ci-dessous).",
      [("SLOT", "The project, A to H (also PRESETS).", "Le projet, A à H (aussi PRESETS).", "A–H", "A–H"),
       ("ERASE", "Select, then OCT+: ERASE PROJECT A?", "Choisir, puis OCT+ : ERASE PROJECT A?", "action", "action"),
       ("LOAD", "Select, then OCT+: LOADED.", "Choisir, puis OCT+ : LOADED.", "action", "action"),
       ("SAVE", "Select, then OCT+: the NAME screen (KNOB 3: a random name), OCT+ to save: SAVED.", "Choisir, puis OCT+ : l'écran NAME (KNOB 3 : un nom au hasard), OCT+ pour écrire : SAVED.", "action", "action")],
      "SAVE › PROJECT, page 5 of 6.", "SAVE › PROJECT, page 5 sur 6.") +
 LI([("Stop the sequencer first (STOP TO SAVE, STOP TO ERASE). EDIT renames the project.", "Arrêtez d'abord le séquenceur (STOP TO SAVE, STOP TO ERASE). EDIT renomme le projet."),
     ("Saving to a slot in use shows OVERWRITE PROJECT A? with its name.", "Si vous enregistrez sur un emplacement occupé, OVERWRITE PROJECT A? s'affiche avec son nom."),
     ("A project loaded with a missing sample says NO SAMPLE after LOADED.", "Un projet chargé avec un échantillon manquant indique NO SAMPLE après LOADED."),
     ("The current music is kept automatically at switch-off (RESTORE LAST). Use a project to keep several pieces, or a version to come back to.",
      "La musique en cours est conservée automatiquement à l'extinction (RESTORE LAST). Utilisez un projet pour conserver plusieurs morceaux, ou une version à laquelle revenir.")]) +
 H3("Phrases: ready-made sequences", "Phrases : des séquences toutes faites") +
 page("vce", "shots/pg_save4.png", "SAVE › PHRASES", "SAVE › PHRASES", "Loads a ready-made sequence on the selected track: 13 factory phrases (ACID, OFFBEAT, MELODY, LEAD, PAD, KEYS, BELL, SUB, CHOP, STUTTER, SLICES, BEAT, ARP), then those of your USER sounds.",
      "Charge une séquence toute faite sur la piste choisie : 13 phrases d'usine (ACID, OFFBEAT, MELODY, LEAD, PAD, KEYS, BELL, SUB, CHOP, STUTTER, SLICES, BEAT, ARP), puis celles de vos sons USER.",
      [("PAT", "The phrase (also PRESETS).", "La phrase (aussi PRESETS).", "list", "liste"),
       ("LOAD", "OCT+ loads it (REPLACE T1 SEQUENCE? if the track holds your own steps). Hold SAVE to undo.", "OCT+ la charge (REPLACE T1 SEQUENCE? si la piste contient vos propres pas). Maintenez SAVE pour annuler.", "action", "action")],
      "SAVE › PHRASES, page 4 of 6.", "SAVE › PHRASES, page 4 sur 6.") +
 H3("Patterns and lists", "Patterns et listes") +
 P2("The Guru-600 keeps up to <b>126 patterns</b> in a pool shared by the eight projects. A pattern is what a track plays: its steps, its LEN, DIV, SWING, GATE and QUANTIZE, and its automation (63 records at most).",
    "Le Guru-600 garde jusqu'à <b>126 patterns</b> dans une réserve commune aux huit projets. Un pattern, c'est ce que joue une piste : ses pas, ses réglages LEN, DIV, SWING, GATE et QUANTIZE, et son automation (63 enregistrements au plus).") +
 P2("Each track has its own <b>list of 16 entries</b>, A to P. An entry holds a pattern (01 to 126), a rest (-, the track is silent), or nothing. It plays 1 to 16 times, or chains into the next entry. The four lists are independent: a two-bar bass line can run under a one-bar beat.",
    "Chaque piste a sa propre <b>liste de 16 entrées</b>, de A à P. Une entrée contient un pattern (01 à 126), un silence (-, la piste se tait) ou rien. Elle se joue de 1 à 16 fois, ou s'enchaîne avec l'entrée suivante. Les quatre listes sont indépendantes : une basse de deux mesures peut tourner sous un rythme d'une mesure.") +
 P2("A track always plays the entry it is on, and editing the track edits that pattern: a new note, a knob recorded, a LEN changed. The pattern is kept by itself when the track changes entry, when you save a project, and with the automatic save.",
    "Une piste joue toujours l'entrée sur laquelle elle se trouve, et modifier la piste modifie ce pattern : une note ajoutée, un bouton enregistré, un LEN changé. Le pattern est gardé tout seul quand la piste change d'entrée, quand vous enregistrez un projet, et par la sauvegarde automatique.") +
 page("vce", "shots/pg_glo1.png", "GLO › SONG", "GLO › SONG", "The four lists: a row per track, the entries in columns. Press <b>GLO</b>.",
      "Les quatre listes : une ligne par piste, les entrées en colonnes. Appuyez sur <b>GLO</b>.",
      [("ENTRY", "The entry of the selected track, A to P.", "L'entrée de la piste choisie, de A à P.", "A–P", "A–P"),
       ("PATTERN", "What OCT+ puts on the entry: a pattern of the pool (01 to 126), REST, NEW (a new empty pattern), COPY (a copy of the entry's pattern, to change without touching the original) or CLEAR (the entry emptied).",
        "Ce qu'OCT+ pose sur l'entrée : un pattern de la réserve (01 à 126), REST (un silence), NEW (un nouveau pattern vide), COPY (une copie du pattern de l'entrée, à modifier sans toucher à l'original) ou CLEAR (l'entrée vidée).", "list", "liste"),
       ("REPS", "How many times the entry plays, 1X to 16X; below 1X, CHAIN joins it to the next entry.",
        "Le nombre de fois où l'entrée se joue, de 1X à 16X ; sous 1X, CHAIN la relie à l'entrée suivante.", "CHAIN, 1X–16X", "CHAIN, 1X–16X"),
       ("SONG", "How the tracks go through their lists while playing: OFF, ON or ONCE (below).", "La façon dont les pistes parcourent leurs listes pendant le jeu : OFF, ON ou ONCE (ci-dessous).", "3 modes", "3 modes")],
      "GLO › SONG, page 1 of 2.", "GLO › SONG, page 1 sur 2.") +
 LI([("<b>The grid</b>: the tracks 1 to 4 in rows, eight entries at a time. A cell shows its pattern's number, - for a rest, a dot when empty. The coloured cell is the entry each track is on; the outlined one is the cursor. Under the grid: the track, the entry and its pattern (T1 B 02), and the SONG mode.",
      "<b>La grille</b> : les pistes 1 à 4 en lignes, huit entrées à la fois. Une case montre le numéro de son pattern, - pour un silence, un point quand elle est vide. La case colorée est l'entrée où se trouve chaque piste ; la case entourée est le curseur. Sous la grille : la piste, l'entrée et son pattern (T1 B 02), et le mode SONG."),
     ("<b>OCT+ with something chosen on PATTERN</b> puts it on the entry. <b>OCT+ with nothing chosen</b> sends the track to the entry: at once when the sequencer is stopped, at the moment set on the LAUNCH page while it plays.",
      "<b>OCT+ avec un choix sur PATTERN</b> le pose sur l'entrée. <b>OCT+ sans choix</b> envoie la piste sur l'entrée : tout de suite quand le séquenceur est arrêté, au moment réglé sur la page LAUNCH pendant le jeu."),
     ("OCT− drops what was chosen on PATTERN; once more, it goes back to HOME. Turning KNOB 1 drops it too.",
      "OCT− abandonne le choix fait sur PATTERN ; un second appui revient à HOME. Tourner KNOB 1 l'abandonne aussi."),
     ("ALGORITHM selects the track, as everywhere. The keys play as usual on this page.",
      "ALGORITHM choisit la piste, comme partout. Les touches jouent normalement sur cette page."),
     ("NEW, COPY and CLEAR need the sequencer stopped (STOP TO EDIT). A pattern of the pool or REST can be put on an entry while playing.",
      "NEW, COPY et CLEAR demandent que le séquenceur soit arrêté (STOP TO EDIT). Un pattern de la réserve ou REST peut être posé sur une entrée pendant le jeu."),
     ("PATTERNS FULL: the 126 patterns are in use. Empty the entries you no longer need with PATTERN › CLEAR: a pattern that no entry names any more frees its number.",
      "PATTERNS FULL : les 126 patterns sont utilisés. Videz les entrées dont vous n'avez plus besoin avec PATTERN › CLEAR : un pattern qu'aucune entrée ne nomme plus libère son numéro."),
     ("A track whose list is empty plays its own steps and does not move: you can keep a track out of the lists.",
      "Une piste dont la liste est vide joue ses propres pas et ne bouge pas : vous pouvez garder une piste hors des listes.")]) +
 H3("SONG: OFF, ON, ONCE", "SONG : OFF, ON, ONCE") +
 LI([("<b>OFF</b>: each track loops the entry it is on (an entry chained to the next ones: the whole chain). You move a track yourself with OCT+: a live arrangement.",
      "<b>OFF</b> : chaque piste boucle l'entrée où elle se trouve (une entrée enchaînée aux suivantes : toute la chaîne). Vous déplacez vous-même une piste avec OCT+ : un arrangement en direct."),
     ("<b>ON</b>: each track moves to its next entry once its repeats are played, and starts its list again after the last one. The lists of different lengths run side by side.",
      "<b>ON</b> : chaque piste passe à l'entrée suivante une fois ses répétitions jouées, et reprend sa liste après la dernière. Des listes de longueurs différentes tournent côte à côte."),
     ("<b>ONCE</b>: PLAY starts each list from its first entry; each track plays its list once, then falls silent; the FM-1 stops when all four are done.",
      "<b>ONCE</b> : PLAY reprend chaque liste à sa première entrée ; chaque piste joue sa liste une fois, puis se tait ; le FM-1 s'arrête quand les quatre ont fini."),
     ("In ON and ONCE, a track moves at the end of its repeats, whatever LAUNCH says. While they play, the play symbol of the header becomes the song's disc.",
      "En ON et ONCE, une piste change d'entrée à la fin de ses répétitions, quel que soit le réglage de LAUNCH. Pendant le jeu, le symbole de lecture de l'en-tête devient le disque du morceau."),
     ("The header shows, next to the selected track, the entry it is on (A to P, - for a rest).",
      "L'en-tête montre, à côté de la piste choisie, l'entrée où elle se trouve (A à P, - pour un silence)."),
     ("A step's conditions (1:2 … 4:4, SEQ › DETAIL) count from the first pass of each entry.",
      "Les conditions d'un pas (1:2 … 4:4, SEQ › DETAIL) se comptent depuis le premier passage de chaque entrée.")]) +
 page("vce", "shots/pg_glo2.png", "GLO › LAUNCH", "GLO › LAUNCH", "When a track you send to another entry (OCT+ on SONG) actually switches, while playing. Press GLO again.",
      "Le moment où une piste que vous envoyez sur une autre entrée (OCT+ sur SONG) change vraiment, pendant le jeu. Appuyez de nouveau sur GLO.",
      [("LAUNCH", "LOOP: at the end of the track's loop, from its first step. BAR: at the next bar. BEAT: at the next beat. NOW: at once, the new pattern taking over at the step the track is on.",
        "LOOP : à la fin de la boucle de la piste, depuis son premier pas. BAR : à la mesure suivante. BEAT : au temps suivant. NOW : tout de suite, le nouveau pattern reprenant au pas où en est la piste.", "4 choices", "4 choix")],
      "GLO › LAUNCH, page 2 of 2.", "GLO › LAUNCH, page 2 sur 2.") +
 P2("A switch waiting for its moment can be replaced: OCT+ on another entry takes its place. STOP cancels it.",
    "Une bascule qui attend son moment peut être remplacée : OCT+ sur une autre entrée prend sa place. STOP l'annule.") +
 H3("SAVE › TOOLS: clearing", "SAVE › TOOLS : effacer") +
 page("vce", "shots/pg_save6.png", "SAVE › TOOLS", "SAVE › TOOLS", "Clearing tools, each with a confirmation.", "Effacements, chacun après confirmation.",
      [("PAT", "CLEAR: the track's sequence and automation (CLEAR T1 SEQUENCE?).", "CLEAR : la séquence et l'automation de la piste (CLEAR T1 SEQUENCE?).", "action", "action"),
       ("SOUND", "Turn right once: INIT (the engine's first sound); twice: CLEAN (its plain voice).", "À droite une fois : INIT (le premier son du moteur) ; deux fois : CLEAN (sa voix nue).", "action", "action"),
       ("LIST", "CLEAR: the selected track's list, every entry emptied (CLEAR T1 LIST?). The patterns stay in the pool.", "CLEAR : la liste de la piste choisie, toutes ses entrées vidées (CLEAR T1 LIST?). Les patterns restent dans la réserve.", "action", "action"),
       ("SONG", "CLEAR: the four lists (CLEAR ALL LISTS?). The patterns stay in the pool.", "CLEAR : les quatre listes (CLEAR ALL LISTS?). Les patterns restent dans la réserve.", "action", "action")],
      "SAVE › TOOLS, page 6 of 6.", "SAVE › TOOLS, page 6 sur 6.") +
 LI([("LIST and SONG need the sequencer stopped (STOP TO EDIT). NOTHING TO CLEAR: there is nothing there.",
      "LIST et SONG demandent que le séquenceur soit arrêté (STOP TO EDIT). NOTHING TO CLEAR : il n'y a rien à effacer.")]) +
 H3("Your music from an earlier version", "Votre musique d'une version précédente") +
 P2("At the first start of 1.8, the Guru-600 turns your projects into patterns and lists by itself: each track's steps become a pattern on its entry A, and the sections of a song made with an earlier version become entries. If you go back to 1.7, it no longer sees the projects saved with 1.8: make a backup with the editor (BACKUP page) before going back; restored once you are on 1.8 again, it brings them back.",
    "Au premier démarrage de la 1.8, le Guru-600 transforme seul vos projets en patterns et en listes : les pas de chaque piste deviennent un pattern sur son entrée A, et les sections d'un morceau fait avec une version précédente deviennent des entrées. Si vous revenez à la 1.7, elle ne voit plus les projets enregistrés avec la 1.8 : faites une sauvegarde avec l'éditeur (page SAUVEGARDE) avant d'y revenir ; restaurée une fois de retour en 1.8, elle les fait revenir."))
