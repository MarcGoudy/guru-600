# 20 · Felucca's other sound engines
ENG = [("ANALOG", "anlg", "Virtual analog: two oscillators (WAVE: SAW, SQR, TRI, SIN, PWM, SYNC, SUB), noise, drive and a resonant filter, low-pass, band-pass or high-pass (EDIT › FILTER).", "Analogique virtuel : deux oscillateurs (WAVE : SAW, SQR, TRI, SIN, PWM, SYNC, SUB), bruit, saturation et un filtre résonant, passe-bas, passe-bande ou passe-haut (EDIT › FILTER).", "CUT RES ATK REL", "12"),
       ("FM6", "fm6", "Six-operator FM: 32 algorithms, a full patch per track, edited on EDIT › OPERATOR, OP ENV and OPERATOR 2, one operator at a time; SLOT selects a factory patch (F1–F8), the track's own (OWN) or a voice of the bank sent by the Felucca web editor (B1–B32).", "FM à six opérateurs : 32 algorithmes, un patch complet par piste, réglé dans EDIT › OPERATOR, OP ENV et OPERATOR 2, un opérateur à la fois ; SLOT choisit un patch d'usine (F1–F8), celui de la piste (OWN) ou une voix de la banque envoyée par l'éditeur web Felucca (B1–B32).", "MLVL MRAT MEG SLOT", "8"),
       ("PHASE", "phas", "Phase distortion, with a second waveform, a second detuned voice mixed in or ring-modulated, a sub-oscillator and a wavefolder (FOLD).", "Distorsion de phase, avec une deuxième forme d'onde, une seconde voix désaccordée, mélangée ou modulée en anneau, un sous-oscillateur et un replieur d'onde (FOLD).", "DCW ENV DTN REL", "6"),
       ("LOFI", "lofi", "Chiptune: pulse, triangle, saw, noise and a wave RAM, stepped envelope, pitch sweep and arpeggio.", "Chiptune : impulsion, triangle, dent de scie, bruit et une RAM d'onde, enveloppe en paliers, balayage de hauteur et arpège.", "WAVE DUTY CRSH REL", "5"),
       ("SAMPLE", "smpl", "A multisampled PIANO and two user slots, USR1 and USR2, that you fill from the Guru-600 editor.", "Un PIANO multi-échantillonné et deux emplacements utilisateur, USR1 et USR2, que vous remplissez depuis l'éditeur Guru-600.", "SET CUT ATK REL", "3"),
       ("VOICE", "vocl", "A singing formant voice: the vowels A E I O U with glides between them (TALK), breath and buzz.", "Une voix chantée à formants : les voyelles A E I O U, glissées (TALK), souffle et bourdonnement.", "VOWL BUZZ BRTH TALK", "4"),
       ("TRIO", "trio", "Three oscillators with ring modulation and sync, into a 12 dB multimode filter, in the style of 8-bit computers.", "Trois oscillateurs avec modulation en anneau et synchro, dans un filtre multimode 12 dB, à la manière des ordinateurs 8 bits.", "CUT RES PW INT2", "5"),
       ("WHEEL", "whel", "A tonewheel organ: 16 drawbar registrations, percussion, key click, drive and a rotary speaker.", "Un orgue à roues phoniques : 16 registrations de tirettes, percussion, clic de touche, saturation et cabine rotative.", "REG PERC DRV ROTR", "5"),
       ("GRAIN", "gran", "Granular textures made from the samples (built-in or user): position, size, density, spread.", "Textures granulaires faites à partir des échantillons (intégrés ou utilisateur) : position, taille, densité, dispersion.", "POS SIZE DENS SPRD", "4"),
       ("PHYS", "phys", "Physical models: modal resonators, strings, struck membranes and sympathetic strings.", "Modèles physiques : résonateurs modaux, cordes, membranes frappées et cordes sympathiques.", "STRC BRIT DAMP POS", "9"),
       ("NOISE", "nois", "Noises from analog to digital: colors, crackle, shift-register and metallic tones.", "Des bruits de l'analogique au numérique : couleurs, crépitements, registres à décalage et sons métalliques.", "FREQ RES COLR REL", "4"),
       ("SLICE", "slce", "A drum break, a piano note or your own sample, cut into slices, one per key; the slices can be set by hand on EDIT › SLICES.", "Un break de batterie, une note de piano ou votre propre échantillon, découpés en tranches, une par touche ; les tranches se règlent à la main dans EDIT › SLICES.", "SRC DIV PTCH DCAY", "2"),
       ("DRUM", "drum", "An 8-lane drum kit (KICK, SNARE, CLAP, HAT CL, HAT OP, TOM, RIM, BELL) on the General MIDI key map, all synthesized: STD and the kits 80, 10, 66, 55, 77, DEEP, TIGHT and PERC; lane levels on EDIT › LANES.", "Une batterie à huit voies (KICK, SNARE, CLAP, HAT CL, HAT OP, TOM, RIM, BELL) sur la répartition General MIDI, toute synthétisée : STD et les kits 80, 10, 66, 55, 77, DEEP, TIGHT et PERC ; niveaux des voies dans EDIT › LANES.", "TUNE TONE DECY SNAP", "4")]
CH("engines", "Felucca's other sound engines", "Les autres moteurs sonores de Felucca",
 P2("Besides P600, each track can use one of thirteen Felucca engines. Change a track's engine by turning PRESETS past the P600 sounds, on SAVE › PRESETS with KNOB 2 (ENG), or by holding EDIT and pressing the engine's key (chapter {ch:layers}). Each engine has its own pages on EDIT (EDIT 1, EDIT 2, then VOICE, VOICE 2, VOICE 3), and its four main settings on HOME.",
    "En plus du moteur P600, chaque piste peut utiliser l'un des treize moteurs de Felucca. Changez le moteur d'une piste en tournant PRESETS au-delà des sons P600, sur SAVE › PRESETS avec KNOB 2 (ENG), ou en maintenant EDIT et en appuyant sur la touche du moteur (chapitre {ch:layers}). Chaque moteur a ses propres pages dans EDIT (EDIT 1, EDIT 2, puis VOICE, VOICE 2, VOICE 3), et ses quatre réglages principaux sur HOME.") +
 table([("Engine", "Moteur"), ("What it is", "Ce que c'est"), ("HOME knobs", "Boutons rotatifs (HOME)"), ("Sounds", "Sons")],
       [[f"<b>{n}</b>", (a, b), k, c] for n, _i, a, b, k, c in ENG]) +
 '<div class="shotrow">' + shot("shots/eng_anlg.png", "ANALOG: EDIT 1.", "ANALOG : EDIT 1.", 180) +
 shot("shots/eng_fm6.png", "FM6: EDIT › OPERATOR.", "FM6 : EDIT › OPERATOR.", 180) +
 shot("shots/eng_slce.png", "SLICE: EDIT › SLICES.", "SLICE : EDIT › SLICES.", 180) +
 shot("shots/eng_drum.png", "DRUM: the drum grid (SEQ › STEP).", "DRUM : la grille de batterie (SEQ › STEP).", 180) + '</div>' +
 H3("DRUM: a tuning for each drum", "DRUM : un accord pour chaque élément") +
 '<div class="split">' + shot("shots/eng_drum_tunes.png", "DRUM › EDIT › TUNES: the first four drums.", "DRUM › EDIT › TUNES : les quatre premiers éléments.", 240) + '<div>' +
 P2("On a DRUM track, TUNE (EDIT 1) moves all eight drums together. Each drum can also have its own pitch: the kick a little lower, the snare a little higher, a tom tuned to the song.",
    "Sur une piste DRUM, TUNE (EDIT 1) déplace les huit éléments ensemble. Chaque élément peut aussi avoir sa propre hauteur : la grosse caisse un peu plus grave, la caisse claire un peu plus aiguë, un tom accordé sur le morceau.") +
 LI([("Choose the DRUM track (ALGORITHM; track 4 at power-on) and press <b>EDIT</b> until <b>TUNES</b> (page 5) and <b>TUNES 2</b> (page 6).",
      "Choisissez la piste DRUM (ALGORITHM ; la piste 4 à l'allumage) et appuyez sur <b>EDIT</b> jusqu'à <b>TUNES</b> (page 5) puis <b>TUNES 2</b> (page 6)."),
     ("TUNES: KNOB 1 to 4 tune KICK, SNARE, CLAP and HATCL; TUNES 2: HATOP, TOM, RIM and BELL. From −12 to +12 semitones (st), an octave down or up; 0, the default, plays the drum as designed.",
      "TUNES : KNOB 1 à 4 accordent KICK, SNARE, CLAP et HATCL ; TUNES 2 : HATOP, TOM, RIM et BELL. De −12 à +12 demi-tons (st), une octave plus bas ou plus haut ; 0, la valeur par défaut, joue l'élément tel qu'il a été conçu."),
     ("Each drum's tuning adds to TUNE: with TUNE moved, every drum follows, and each keeps its own offset.",
      "L'accord de chaque élément s'ajoute à TUNE : si TUNE bouge, tous les éléments suivent, et chacun garde son propre écart."),
     ("<b>A different pitch on one step</b>: in the drum grid (SEQ › STEP), hold the step, open TUNES and turn the drum's knob. That step plays the drum at that pitch, the others as set; the list of locks shows it as T.KICK, T.SNARE… (chapter {ch:seq}).",
      "<b>Une autre hauteur sur un seul pas</b> : dans la grille de batterie (SEQ › STEP), maintenez le pas, ouvrez TUNES et tournez le bouton de l'élément. Ce pas joue l'élément à cette hauteur, les autres comme réglé ; la liste des verrous l'affiche sous la forme T.KICK, T.SNARE… (chapitre {ch:seq})."),
     ("The tunings are kept with the sound in a USER place and with the project. A kit you load, and every project of before, plays with every drum at 0.",
      "Les accords sont gardés avec le son dans un emplacement USER et avec le projet. Un kit que vous chargez, comme tout projet d'avant, joue avec tous les éléments à 0.")]) +
 '</div></div>' +
 H3("Samples: NO SAMPLE", "Échantillons : NO SAMPLE") +
 LI([("SAMPLE, GRAIN and SLICE can play your own samples from the user slots USR1 and USR2. Send them from the SAMPLES page of the Guru-600 editor (chapter {ch:editor}). The FM-1 cannot record a sample.",
      "SAMPLE, GRAIN et SLICE peuvent jouer vos propres échantillons depuis les emplacements USR1 et USR2. Envoyez-les depuis la page SAMPLES de l'éditeur Guru-600 (chapitre {ch:editor}). Le FM-1 ne sait pas enregistrer un échantillon."),
     ("An empty slot plays a plain sine wave at the note's pitch, and the band says NO SAMPLE, once per track and slot.",
      "Un emplacement vide joue une simple sinusoïde à la hauteur de la note, et le bandeau indique NO SAMPLE, une fois par piste et par emplacement."),
     ("Each slot holds 80 KB.",
      "Chaque emplacement contient 80 Ko.")]) +
 H3("Good to know", "Bon à savoir") +
 LI([("A DRUM track plays its kit on the keys and shows a grid instead of the piano roll on SEQ › STEP (chapter {ch:seq}). Its sounds ignore the envelope, glide and chord keys.",
      "Une piste DRUM joue son kit sur les touches et affiche une grille au lieu du piano roll sur SEQ › STEP (chapitre {ch:seq}). Ses sons ignorent l'enveloppe, le glide et les accords."),
     ("SLICE plays one slice per key, from the lowest key upward, ignoring the scale.", "SLICE joue une tranche par touche, de la touche la plus grave vers le haut, sans tenir compte de la gamme."),
     ("VOICE plays four notes at most, GRAIN and PHYS three, FM6 six, P600 six or eight (MIXER › POLY), the others eight (within the FM-1's eight voices).",
      "VOICE joue quatre notes au plus, GRAIN et PHYS trois, FM6 six, P600 six ou huit (MIXER › POLY), les autres huit (dans la limite des huit voix du FM-1)."),
     ("The FM6 patches are edited in the Felucca web editor; the samples and the full backups are made in the Guru-600 editor (chapter {ch:editor}).", "Les patchs FM6 se règlent dans l'éditeur web Felucca ; les échantillons et les sauvegardes complètes se font dans l'éditeur Guru-600 (chapitre {ch:editor}).")]) +
 felucca("Engines", "Felucca's engines page describes each engine and its settings.",
         "La page des moteurs de Felucca décrit chaque moteur et ses réglages."))
