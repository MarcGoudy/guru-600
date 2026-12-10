# 14 · Scales, chords and the chord memory
CH("chords", "Scales, chords and the chord follow", "Gammes, accords et chord follow",
 P2("Press <b>SEL</b>: three pages, SEL (the scale), CHORD (the chord keys) and FOLLOW (the chord follow). They act on the selected track; on a DRUM track the keys keep their drum mapping.",
    "Appuyez sur <b>SEL</b> : trois pages, SEL (la gamme), CHORD (les accords) et FOLLOW (le chord follow). Elles agissent sur la piste choisie ; sur une piste DRUM, les touches gardent leur répartition de batterie.") +
 page("osc", "shots/pg_scl1.png", "SEL 1/3", "SEL 1/3", "The scale the keys play in.", "La gamme dans laquelle jouent les touches.",
      [("ROOT", "The scale's root note, C to B.", "La note de départ de la gamme, de C à B.", "12 notes", "12 notes"),
       ("SCL", "The scale: CHR (chromatic: no scale), MAJ, MIN, DOR, MIX, PEN, MPEN, HARM, PHRY, LYD, LOC, MEL, BLUES, WHOLE, DIMHW, DIMWH.", "La gamme : CHR (chromatique : pas de gamme), MAJ, MIN, DOR, MIX, PEN, MPEN, HARM, PHRY, LYD, LOC, MEL, BLUES, WHOLE, DIMHW, DIMWH.", "16 scales", "16 gammes"),
       ("QNT", "How the keys follow the scale: OFF (every key plays its own note), SNAP (a note outside the scale is moved down into it), WHITE (the scale on the white keys only: C4 plays ROOT, the black keys are silent), SEQ (like SNAP, and the sequence also plays in the scale), SEQ+T (like SEQ, and TRN transposes the sequence too).", "Comment les touches suivent la gamme : OFF (chaque touche joue sa note), SNAP (une note hors gamme est ramenée dans la gamme, vers le bas), WHITE (la gamme sur les seules touches blanches : C4 joue ROOT, les noires sont muettes), SEQ (comme SNAP, et la séquence joue aussi dans la gamme), SEQ+T (comme SEQ, et TRN transpose aussi la séquence).", "5 modes", "5 modes"),
       ("TRN", "Transposes what the keys play, in semitones.", "Transpose ce que jouent les touches, en demi-tons.", "−24 / +24 st", "−24 / +24 st")],
      "The SEL page.", "La page SEL.") +
 LI([("MENU › CONTROL › <b>SCALE LEDS</b> ON lights the keys of the scale.", "MENU › CONTROL › <b>SCALE LEDS</b> sur ON éclaire les touches de la gamme."),
     ("<b>The keys play strange notes?</b> SCL is not on CHR, QNT is not OFF, or TRN is not 0: reset them.", "<b>Les touches jouent des notes étranges ?</b> SCL n'est pas sur CHR, QNT pas sur OFF, ou TRN pas à 0 : rétablissez ces réglages."),
     ("Hold SEL to open a quick screen where a key sets the root instantly (chapter {ch:layers}).", "Maintenu, SEL ouvre un écran rapide où une touche règle aussitôt la note de départ (chapitre {ch:layers}).")]) +
 page("osc", "shots/pg_scl2.png", "CHORD 2/3", "CHORD 2/3", "One finger plays a chord. Press SEL again.", "Un doigt joue un accord. Appuyez de nouveau sur SEL.",
      [("CHRD", "The chord keys: OFF, DIA3 (the scale's triads: every chord is in key), DIA7 (the scale's sevenths), MAJ, MIN, DOM7, MAJ7, MIN7, SUS4, POW (fixed shapes on every key), MEM (your own chord, below).", "Les accords : OFF, DIA3 (les triades de la gamme : chaque accord est dans la tonalité), DIA7 (les septièmes de la gamme), MAJ, MIN, DOM7, MAJ7, MIN7, SUS4, POW (des formes fixes sur chaque touche), MEM (votre propre accord, ci-dessous).", "11 choices", "11 choix"),
       ("VOIC", "The voicing: CLOSE, OPEN (spread out), INV1, INV2 (inversions), +OCT (the root added an octave below; a seventh then drops its fifth).", "La disposition : CLOSE (serré), OPEN (écarté), INV1, INV2 (renversements), +OCT (la fondamentale ajoutée à l'octave inférieure ; une septième perd alors sa quinte).", "5 choices", "5 choix"),
       ("LEARN", "The chord memory: turn right to select LEARN, then press OCT+.", "La mémoire d'accords : tournez à droite pour choisir LEARN, puis OCT+.", "action", "action")],
      "The CHORD page.", "La page CHORD.") +
 P2("DIA3 and DIA7 follow the scale set on the SEL page (with SCL on CHR, the major scale of ROOT); a key outside the scale takes the scale note below it. A chord uses as many voices as it has notes. In MONO, LEG or UNI, the track plays only the chord's root; DRUM and SLICE tracks ignore the chord keys.",
    "DIA3 et DIA7 suivent la gamme réglée sur la page SEL (avec SCL sur CHR, la gamme majeure de ROOT) ; une touche hors gamme prend la note de la gamme juste en dessous. Un accord utilise autant de voix qu'il a de notes. En MONO, LEG ou UNI, la piste ne joue que la fondamentale de l'accord ; les pistes DRUM et SLICE ignorent les accords.") +
 H3("The chord memory (MEM)", "La mémoire d'accords (MEM)") +
 P2("Play a chord of up to four notes once: each key then plays that chord built on it.",
    "Jouez une fois un accord de quatre notes au plus : chaque touche joue ensuite cet accord bâti sur elle.") +
 STEPS([("On the CHORD page, turn <b>KNOB 3</b> right (LEARN).",
         "Sur la page CHORD, tournez <b>KNOB 3</b> à droite (LEARN)."),
        ("Press <b>OCT+</b>: PLAY THE CHORD.",
         "Appuyez sur <b>OCT+</b> : PLAY THE CHORD."),
        ("Play the notes of your chord, together or one after the other (four different notes at most).",
         "Jouez les notes de votre accord, ensemble ou l'une après l'autre (quatre notes différentes au plus)."),
        ("Press <b>OCT+</b> again: CHORD KEPT: MEM. Each key plays your chord.",
         "Appuyez de nouveau sur <b>OCT+</b> : CHORD KEPT: MEM. Chaque touche joue votre accord.")]) +
 LI([("The chord's shape is measured from its lowest note: C E G B gives a major seventh chord on every key.",
      "La forme de l'accord se mesure depuis sa note la plus grave : C E G B donne un accord de septième majeure sur chaque touche."),
     ("The notes may span more than an octave (up to 31 semitones above the lowest).", "Les notes peuvent couvrir plus d'une octave (jusqu'à 31 demi-tons au-dessus de la plus grave)."),
     ("No note played before the second OCT+: NO NOTE, nothing changes. Leaving the page cancels the learning.",
      "Aucune note jouée avant le second OCT+ : NO NOTE, rien ne change. Quitter la page annule l'apprentissage."),
     ("The chord memory belongs to the track: it stays when you change sounds, and it is saved with the project. VOIC applies to it too.",
      "La mémoire d'accords appartient à la piste : elle reste quand vous changez de son, et elle est enregistrée avec le projet. VOIC s'y applique aussi."),
     ("Back to normal keys: CHRD = OFF. Your chord stays in memory: CHRD = MEM brings it back.",
      "Retour aux touches normales : CHRD = OFF. Votre accord reste en mémoire : CHRD = MEM le ramène."),
     ("On the CHORD page, OCT− and OCT+ do not change the octave: they control the LEARN action.",
      "Sur la page CHORD, OCT− et OCT+ ne changent pas l'octave : ils pilotent l'action LEARN.")]) +
 H3("The chord follow (FOLLOW)", "Le chord follow (FOLLOW)") +
 P2("A bass line or an arpeggio written once follows the chords another track plays: write it in the key of its ROOT (SEL page), choose the track it follows, and it moves with every chord, live or from the sequencer.",
    "Une basse ou un arpège écrit une seule fois suit les accords qu'une autre piste joue : écrivez-le dans la tonalité de sa note ROOT (page SEL), choisissez la piste à suivre, et il se déplace avec chaque accord, joué en direct ou par le séquenceur.") +
 page("osc", "shots/pg_scl3.png", "FOLLOW 3/3", "FOLLOW 3/3", "The chord follow of the selected track. Press SEL a third time.", "Le chord follow de la piste choisie. Appuyez une troisième fois sur SEL.",
      [("FOLLOW", "The track whose chords this one follows: OFF, or T1 to T4 (never itself).", "La piste dont celle-ci suit les accords : OFF, ou T1 à T4 (jamais elle-même).", "OFF, T1–T4", "OFF, T1–T4"),
       ("MODE", "KEY: every note moves by the distance from ROOT to the chord's note (the nearest way, up to 6 semitones). SCALE: every note moves along the track's own scale by as many degrees: it stays in key. FIT: every note goes to the chord's nearest note.",
        "KEY : chaque note se déplace de l'écart entre ROOT et la note de l'accord (par le chemin le plus court, 6 demi-tons au plus). SCALE : chaque note glisse d'autant de degrés dans la gamme de la piste : elle reste dans la tonalité. FIT : chaque note va sur la note de l'accord la plus proche.", "3 modes", "3 modes"),
       ("NOTE", "With KEY and SCALE, the chord's note that counts: ROOT (worked out from its notes, inversions too), LOW (its lowest), HIGH (its highest) or LAST (the one started last).",
        "Avec KEY et SCALE, la note de l'accord qui compte : ROOT (déduite de ses notes, renversements compris), LOW (sa plus grave), HIGH (sa plus aiguë) ou LAST (la dernière commencée).", "4 choices", "4 choix")],
      "The FOLLOW page.", "La page FOLLOW.") +
 LI([("The chord is what the followed track sounds: the notes it starts together (a step's notes, a chord key, keys held at once). A new chord starts when it starts a note while none of its notes is held.",
      "L'accord, c'est ce que fait entendre la piste suivie : les notes qu'elle commence ensemble (les notes d'un pas, un accord de touche, des touches tenues à la fois). Un nouvel accord commence quand elle commence une note alors qu'aucune de ses notes n'est tenue."),
     ("Everything the following track plays moves: its steps, its keys, the MIDI it receives, its arpeggio. Its sequence itself does not change: FOLLOW on OFF, it plays its own notes again.",
      "Tout ce que joue la piste qui suit se déplace : ses pas, ses touches, le MIDI reçu, son arpège. Sa séquence elle-même ne change pas : FOLLOW sur OFF, elle rejoue ses propres notes."),
     ("Until the followed track has played a chord, nothing moves (the page says NO CHORD YET). STOP forgets the chords.",
      "Tant que la piste suivie n'a pas joué d'accord, rien ne bouge (la page indique NO CHORD YET). STOP oublie les accords."),
     ("A DRUM or SLICE track neither follows nor leads. The settings are saved with the project.",
      "Une piste DRUM ou SLICE ne suit pas et ne sert pas de guide. Les réglages sont enregistrés avec le projet."),
     ("Example: T1 plays C, F and G chords; T2 holds a bass line written in C (ROOT C). FOLLOW of T2 on T1, MODE KEY: the bass line plays in C, then in F, then in G.",
      "Exemple : T1 joue les accords de do, fa et sol ; T2 contient une basse écrite en do (ROOT C). FOLLOW de T2 sur T1, MODE KEY : la basse joue en do, puis en fa, puis en sol.")]) +
 felucca("Scale-Keyboard", "Felucca's scale keyboard page describes the scales, QNT and the chord keys.",
         "La page du clavier à gamme de Felucca décrit les gammes, QNT et les accords."))
