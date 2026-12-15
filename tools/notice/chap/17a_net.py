# 17a · Bluetooth MIDI, Wi-Fi and Ableton Link (1.7: the FM-1's radio)
CH("net", "Bluetooth, Wi-Fi, MIDI and Ableton Link", "Bluetooth, Wi-Fi, MIDI et Ableton Link",
 P2("Since version 1.7, the Guru-600 uses the radio built into the FM-1. <b>Bluetooth MIDI</b> lets a phone, a tablet or a computer play the FM-1 without a cable, and the FM-1 play them. <b>Wi-Fi</b> and <b>Ableton Link</b> let the FM-1 play in time with Ableton Live and the many applications that use Link: one tempo, one start, one stop for everyone. Since 1.8, the Wi-Fi also carries <b>MIDI</b>, and with it <b>the Guru-600 editor without a cable</b>.",
    "Depuis la version 1.7, le Guru-600 utilise la radio intégrée au FM-1. Le <b>Bluetooth MIDI</b> permet à un téléphone, une tablette ou un ordinateur de jouer le FM-1 sans câble, et au FM-1 de les jouer. Le <b>Wi-Fi</b> et <b>Ableton Link</b> permettent au FM-1 de jouer en rythme avec Ableton Live et les nombreuses applications qui utilisent Link : un même tempo, un même départ, un même arrêt pour tous. Depuis la 1.8, le Wi-Fi transporte aussi le <b>MIDI</b>, et avec lui <b>l'éditeur Guru-600 sans câble</b>.") +
 P2("Everything is set in MENU › NETWORK (chapter {ch:menu}). The name and password of a Wi-Fi network are typed in the Guru-600 editor (chapter {ch:editor}), since the FM-1 has no keyboard for them.",
    "Tout se règle dans MENU › NETWORK (chapitre {ch:menu}). Le nom et le mot de passe d'un réseau Wi-Fi se tapent dans l'éditeur Guru-600 (chapitre {ch:editor}), puisque le FM-1 n'a pas de clavier pour les saisir.") +
 '<div class="shotrow">' + shot("shots/bt_ask.png", "The question at the first power-on.", "La question du premier démarrage.", 200) +
 shot("shots/menu_5_wifi.png", "MENU › NETWORK.", "MENU › NETWORK.", 200) + shot("shots/pg_clock_link.png", "HOME › CLOCK, CLK on LINK.", "HOME › CLOCK, CLK sur LINK.", 200) + '</div>' +

 H3("On the FM-1's screen", "Sur l'écran du FM-1") +
 LI([("At the top of the screen, left of the battery, a <b>Wi-Fi icon</b> appears when the FM-1 is connected to a network: one to three arcs depending on the signal. It is full while the FM-1's own HOTSPOT is running.",
      "En haut de l'écran, à gauche de la batterie, une <b>icône Wi-Fi</b> apparaît quand le FM-1 est connecté à un réseau : un à trois arcs selon le signal. Elle est pleine quand le HOTSPOT du FM-1 fonctionne."),
     ("A <b>Bluetooth logo</b> appears there while a Bluetooth MIDI device is connected. The icons sit against the battery: Bluetooth closest, then Wi-Fi.",
      "Un <b>logo Bluetooth</b> y apparaît tant qu'un appareil Bluetooth MIDI est relié. Les icônes sont collées à la batterie : le Bluetooth au plus près, puis le Wi-Fi."),
     ("When the octave is transposed (OCT +1…), that place shows the octave instead, and the icons are hidden; they come back as soon as the octave is back to 0.",
      "Quand l'octave est transposée (OCT +1…), cet endroit affiche l'octave à la place, et les icônes s'effacent ; elles reviennent dès que l'octave revient à 0.")]) +
 H3("At the first power-on: TURN ON BLUETOOTH?", "Au premier démarrage : TURN ON BLUETOOTH?") +
 P2("A few seconds after the start screen, the FM-1 asks once whether to switch Bluetooth on:",
    "Quelques secondes après l'écran de démarrage, le FM-1 demande une seule fois s'il doit allumer le Bluetooth :") +
 LI([("<b>OCT+ (YES)</b>: Bluetooth MIDI is on, and the FM-1 can be seen by phones, tablets and computers.",
      "<b>OCT+ (YES)</b> : le Bluetooth MIDI est allumé, et le FM-1 est visible des téléphones, tablettes et ordinateurs."),
     ("<b>OCT− (NO)</b>: Bluetooth stays off.", "<b>OCT− (NO)</b> : le Bluetooth reste éteint."),
     ("The answer is kept: the question does not come back. You can change your mind at any time in MENU › NETWORK › BLUETOOTH, as the second line of the question reminds you (MENU > NETWORK LATER).",
      "La réponse est gardée : la question ne revient plus. Vous pouvez changer d'avis à tout moment dans MENU › NETWORK › BLUETOOTH, comme le rappelle la deuxième ligne de la question (MENU > NETWORK LATER)."),
     ("The question also appears once on an FM-1 updated from an earlier version of the Guru-600, and again after RESET GURU-600 (chapter {ch:reset}).",
      "La question apparaît aussi une fois sur un FM-1 mis à jour depuis une version précédente du Guru-600, et de nouveau après RESET GURU-600 (chapitre {ch:reset})."),
     ("While the question is shown, the other buttons do nothing: answer it first.",
      "Tant que la question est affichée, les autres boutons ne font rien : répondez d'abord.")]) +

 H3("When the radio starts", "Quand la radio démarre") +
 P2("The radio starts only if something uses it: BLUETOOTH on ON, WIFI on JOIN or HOTSPOT, or CLK on LINK. It then starts about three seconds after the start screen, and the sound stops for about one second while it adjusts itself. This happens once per power-on. If none of the three is used, the radio stays off: nothing changes compared with earlier versions, and there is no silence.",
    "La radio ne démarre que si quelque chose l'utilise : BLUETOOTH sur ON, WIFI sur JOIN ou HOTSPOT, ou CLK sur LINK. Elle démarre alors environ trois secondes après l'écran de démarrage, et le son s'interrompt environ une seconde pendant qu'elle se règle. Cela n'arrive qu'une fois par allumage. Si aucun des trois n'est utilisé, la radio reste éteinte : rien ne change par rapport aux versions précédentes, et il n'y a aucun silence.") +
 BOX("note", ("Once started, the radio stays on until the FM-1 is switched off, even if you then set BLUETOOTH to OFF and WIFI to OFF. At the next power-on, it starts only if something still uses it.",
              "Une fois démarrée, la radio reste allumée jusqu'à l'extinction du FM-1, même si vous réglez ensuite BLUETOOTH et WIFI sur OFF. Au prochain allumage, elle ne démarre que si quelque chose l'utilise encore.")) +

 H3("Bluetooth MIDI: playing without a cable", "Bluetooth MIDI : jouer sans câble") +
 P2("With BLUETOOTH on ON, the FM-1 appears in Bluetooth MIDI under the name <b>Guru-600</b> followed by four characters of its own, which tell two FM-1s apart.",
    "Avec BLUETOOTH sur ON, le FM-1 apparaît en Bluetooth MIDI sous le nom <b>Guru-600</b> suivi de quatre caractères qui lui sont propres et distinguent deux FM-1.") +
 LI([("<b>Towards the FM-1</b>: notes, controllers (CC), program changes, pitch bend and the MIDI clock received over Bluetooth act as those received over USB or the MIDI socket: they play the tracks as set in MENU › MIDI › MIDI IN (chapter {ch:midi}).",
      "<b>Vers le FM-1</b> : les notes, contrôleurs (CC), changements de programme, l'infléchissement de hauteur et l'horloge MIDI reçus en Bluetooth agissent comme ceux reçus en USB ou par la prise MIDI : ils jouent les pistes selon MENU › MIDI › MIDI IN (chapitre {ch:midi})."),
     ("<b>From the FM-1</b>: everything the FM-1 sends over USB MIDI also goes out over Bluetooth: the notes of its keys, the sequencer's notes and its CCs.",
      "<b>Depuis le FM-1</b> : tout ce que le FM-1 envoie en MIDI USB part aussi en Bluetooth : les notes de ses touches, celles du séquenceur et ses CC."),
     ("<b>From the MIDI socket</b>: what a keyboard plugged into the FM-1's MIDI socket sends (notes, controllers) also goes out over Bluetooth and over Wi-Fi. It never goes back out over USB, and nothing that comes in over USB, Bluetooth or Wi-Fi is sent back: no loop with music software.",
      "<b>Depuis la prise MIDI</b> : ce qu'envoie un clavier branché sur la prise MIDI du FM-1 (notes, contrôleurs) part aussi en Bluetooth et par le Wi-Fi. Cela ne repart jamais vers l'USB, et rien de ce qui arrive par l'USB, le Bluetooth ou le Wi-Fi n'est renvoyé : pas de boucle avec un logiciel de musique."),
     ("<b>Not over Bluetooth</b>: system exclusive messages (SysEx). The Guru-600 editor, the installation page and the sending of Prophet-600 sounds need the USB cable.",
      "<b>Pas en Bluetooth</b> : les messages système exclusifs (SysEx). L'éditeur Guru-600, la page d'installation et l'envoi de sons Prophet-600 demandent le câble USB."),
     ("<b>The Bluetooth clock</b>: to let a Bluetooth device set the tempo and start the sequencer, set HOME › CLOCK › CLK to <b>BT</b>.",
      "<b>L'horloge Bluetooth</b> : pour qu'un appareil Bluetooth donne le tempo et lance le séquenceur, réglez HOME › CLOCK › CLK sur <b>BT</b>.")]) +
 H4("Connecting a Mac", "Connecter un Mac") +
 STEPS([("Open the <b>Audio MIDI Setup</b> application (in Applications › Utilities).",
         "Ouvrez l'application <b>Configuration audio et MIDI</b> (dans Applications › Utilitaires)."),
        ("Menu <b>Window › Show MIDI Studio</b>.", "Menu <b>Fenêtre › Afficher le studio MIDI</b>."),
        ("Click the Bluetooth icon in the toolbar (<b>Configure Bluetooth</b>).", "Cliquez sur l'icône Bluetooth de la barre d'outils (<b>Configurer le Bluetooth</b>)."),
        ("In the list, find <b>Guru-600</b> followed by its four characters and click <b>Connect</b>.",
         "Dans la liste, repérez <b>Guru-600</b> suivi de ses quatre caractères et cliquez sur <b>Se connecter</b>."),
        ("The FM-1 is now a MIDI port in every music application on the Mac, under the same name followed by <b>Bluetooth</b>.",
         "Le FM-1 est maintenant un port MIDI dans toutes les applications de musique du Mac, sous le même nom suivi de <b>Bluetooth</b>.")]) +
 H4("Connecting a phone or a tablet", "Connecter un téléphone ou une tablette") +
 P2("On an iPhone or an iPad, Bluetooth MIDI devices are connected from inside the music application, not from the Bluetooth settings of the phone: look for a <b>Bluetooth MIDI</b> setting in the application (in GarageBand: Settings › Advanced › Bluetooth MIDI Devices), then choose the Guru-600. On Android, use an application that supports Bluetooth MIDI in the same way.",
    "Sur un iPhone ou un iPad, les appareils Bluetooth MIDI se connectent depuis l'application de musique, pas depuis les réglages Bluetooth du téléphone : cherchez un réglage <b>Bluetooth MIDI</b> dans l'application (dans GarageBand : Réglages › Avancé › Appareils MIDI Bluetooth), puis choisissez le Guru-600. Sur Android, utilisez de la même façon une application qui gère le Bluetooth MIDI.") +
 QA([("The FM-1 does not appear in the list.", "Le FM-1 n'apparaît pas dans la liste.",
      "Check that MENU › NETWORK › BLUETOOTH is on ON. If it was off at power-on, the radio starts three seconds after you switch it on. If the FM-1 is already connected to another device, disconnect it there first.",
      "Vérifiez que MENU › NETWORK › BLUETOOTH est sur ON. S'il était éteint à l'allumage, la radio démarre trois secondes après que vous l'avez allumé. Si le FM-1 est déjà connecté à un autre appareil, déconnectez-le d'abord de celui-ci."),
     ("Connected, but nothing plays.", "Connecté, mais rien ne joue.",
      "The notes arrive on a channel that MIDI IN does not use: set MENU › MIDI › MIDI IN to SEL to check (chapter {ch:midi}).",
      "Les notes arrivent sur un canal que MIDI IN n'utilise pas : réglez MENU › MIDI › MIDI IN sur SEL pour vérifier (chapitre {ch:midi})."),
     ("I do not want Bluetooth.", "Je ne veux pas du Bluetooth.",
      "Set MENU › NETWORK › BLUETOOTH to OFF: the FM-1 disappears from the lists and nothing goes out over Bluetooth any more.",
      "Réglez MENU › NETWORK › BLUETOOTH sur OFF : le FM-1 disparaît des listes et plus rien ne passe en Bluetooth.")]) +

 H3("A Bluetooth MIDI keyboard on the FM-1", "Un clavier MIDI Bluetooth sur le FM-1") +
 '<div class="split">' + shot("shots/net_keyboard.png", "MENU › NETWORK › KEYBOARD.", "MENU › NETWORK › KEYBOARD.", 240) + '<div>' +
 P2("The FM-1 can also connect, by itself, to a Bluetooth MIDI keyboard or controller, or to a second FM-1 running the Guru-600: you play it from there, with no cable and no computer.",
    "Le FM-1 peut aussi se connecter lui-même à un clavier ou un contrôleur MIDI Bluetooth, ou à un second FM-1 sous Guru-600 : vous le jouez de là, sans câble ni ordinateur.") +
 STEPS([("Switch the keyboard on and make it available in Bluetooth MIDI (see its manual). It must not be connected to a phone or a computer.",
         "Allumez le clavier et rendez-le disponible en Bluetooth MIDI (voir son mode d'emploi). Il ne doit pas être connecté à un téléphone ou à un ordinateur."),
        ("On the FM-1: MENU (HOME held) › NETWORK tab (ALGORITHM) › <b>KEYBOARD</b> row (PRESETS). BLUETOOTH, the row above, must be on ON.",
         "Sur le FM-1 : MENU (HOME maintenu) › onglet NETWORK (ALGORITHM) › ligne <b>KEYBOARD</b> (PRESETS). BLUETOOTH, la ligne au-dessus, doit être sur ON."),
        ("Turn a knob: after OFF come the names of the Bluetooth MIDI devices nearby, as they are heard. Stop on your keyboard.",
         "Tournez un bouton : après OFF viennent les noms des appareils Bluetooth MIDI proches, au fur et à mesure qu'ils sont entendus. Arrêtez-vous sur votre clavier."),
        ("After a moment the band says <b>KEYBOARD ON</b> and the Bluetooth sign lights up in the header: play.",
         "Au bout d'un instant, le bandeau affiche <b>KEYBOARD ON</b> et le signe Bluetooth s'allume dans l'en-tête : jouez.")]) +
 '</div></div>' +
 LI([("<b>Which track plays</b>: the keyboard plays the tracks as MENU › MIDI › MIDI IN sets (chapter {ch:midi}). With CH1-4, a keyboard on channel 1 plays track 1; with SEL, it plays the track selected.",
      "<b>Quelle piste joue</b> : le clavier joue les pistes selon MENU › MIDI › MIDI IN (chapitre {ch:midi}). Avec CH1-4, un clavier sur le canal 1 joue la piste 1 ; avec SEL, il joue la piste choisie."),
     ("<b>At every power-on</b> the FM-1 looks for the keyboard it kept and connects to it within a few seconds once it is on. If the keyboard goes out of reach or switches off, the band says <b>KEYBOARD LOST</b>, and the FM-1 finds it again when it comes back, within about twenty seconds.",
      "<b>À chaque allumage</b>, le FM-1 cherche le clavier qu'il a gardé et s'y connecte en quelques secondes une fois celui-ci allumé. Si le clavier s'éloigne ou s'éteint, le bandeau affiche <b>KEYBOARD LOST</b>, et le FM-1 le retrouve quand il revient, en une vingtaine de secondes au plus."),
     ("If the band shows <b>CODE</b> followed by six digits, the keyboard asks for a code: type it on the keyboard if it has a way to. Most keyboards connect without a code.",
      "Si le bandeau affiche <b>CODE</b> suivi de six chiffres, le clavier demande un code : tapez-le sur le clavier s'il le permet. La plupart des claviers se connectent sans code."),
     ("<b>One Bluetooth link at a time</b>: while a keyboard is connected, a phone or a computer cannot connect to the FM-1 over Bluetooth (USB and Wi-Fi still work). To connect a computer over Bluetooth, set KEYBOARD to OFF.",
      "<b>Un seul lien Bluetooth à la fois</b> : tant qu'un clavier est connecté, un téléphone ou un ordinateur ne peut pas se connecter au FM-1 en Bluetooth (l'USB et le Wi-Fi fonctionnent toujours). Pour connecter un ordinateur en Bluetooth, réglez KEYBOARD sur OFF."),
     ("<b>A second FM-1</b> with the Guru-600 appears in the list as Guru-600 followed by its four characters: its keys then play the first one.",
      "<b>Un second FM-1</b> sous Guru-600 apparaît dans la liste sous le nom Guru-600 suivi de ses quatre caractères : ses touches jouent alors le premier.")]) +
 QA([("My keyboard does not appear.", "Mon clavier n'apparaît pas.",
      "It must offer Bluetooth MIDI (BLE MIDI): keyboards with USB only, and Bluetooth keyboards made for typing, do not appear. Check that it is not connected to another device and that BLUETOOTH is on ON, then stay on the KEYBOARD row a few seconds: the list fills as the devices are heard.",
      "Il doit proposer le Bluetooth MIDI (BLE MIDI) : les claviers seulement USB, et les claviers Bluetooth faits pour taper du texte, n'apparaissent pas. Vérifiez qu'il n'est pas connecté à un autre appareil et que BLUETOOTH est sur ON, puis restez quelques secondes sur la ligne KEYBOARD : la liste se remplit au fur et à mesure que les appareils sont entendus."),
     ("KEYBOARD ON, but nothing plays.", "KEYBOARD ON, mais rien ne joue.",
      "The keyboard sends on a channel that MIDI IN does not use, or the track it plays is muted or very quiet: set MENU › MIDI › MIDI IN to SEL to check (chapter {ch:midi}).",
      "Le clavier envoie sur un canal que MIDI IN n'utilise pas, ou la piste qu'il joue est coupée ou très faible : réglez MENU › MIDI › MIDI IN sur SEL pour vérifier (chapitre {ch:midi}).")]) +

 H3("Wi-Fi: the road for Link and MIDI", "Wi-Fi : la route de Link et du MIDI") +
 P2("The Guru-600's Wi-Fi does not go on the internet: it lets Link and MIDI reach the other devices. MENU › NETWORK › WIFI has three settings:",
    "Le Wi-Fi du Guru-600 ne va pas sur internet : il permet à Link et au MIDI de rejoindre les autres appareils. MENU › NETWORK › WIFI a trois réglages :") +
 LI([("<b>OFF</b>: no Wi-Fi (the factory setting).", "<b>OFF</b> : pas de Wi-Fi (le réglage d'usine)."),
     ("<b>JOIN</b>: the FM-1 joins your home network, the one of your router, like a phone. At each power-on it joins by itself the best network it knows.",
      "<b>JOIN</b> : le FM-1 rejoint le réseau de votre box, comme un téléphone. À chaque allumage, il rejoint de lui-même le meilleur réseau qu'il connaît."),
     ("<b>HOTSPOT</b>: the FM-1 creates its own Wi-Fi network, with no router: on stage, in a rehearsal room, outdoors. Its name and its password appear in MENU › NETWORK (NETWORK and PASSWORD rows). Join it from the phone, the tablet or the computer like any Wi-Fi network.",
      "<b>HOTSPOT</b> : le FM-1 crée son propre réseau Wi-Fi, sans box : sur scène, en répétition, en plein air. Son nom et son mot de passe s'affichent dans MENU › NETWORK (lignes NETWORK et PASSWORD). Rejoignez-le depuis le téléphone, la tablette ou l'ordinateur comme n'importe quel réseau Wi-Fi.")]) +
 BOX("warn", ("The FM-1 only sees <b>2.4 GHz</b> networks protected by <b>WPA2</b> (a router set to WPA2/WPA3 works). Networks in 5 GHz or 6 GHz are invisible to it. Many routers give their 2.4 GHz network its own name, often ending in 2.4 or 2G: that is the one to give the FM-1.",
              "Le FM-1 ne voit que les réseaux <b>2,4 GHz</b> protégés en <b>WPA2</b> (une box réglée en WPA2/WPA3 convient). Les réseaux en 5 GHz ou 6 GHz lui sont invisibles. Beaucoup de box donnent à leur réseau 2,4 GHz un nom à lui, souvent terminé par 2.4 ou 2G : c'est celui-là qu'il faut donner au FM-1.")) +
 H4("Joining your network, step by step", "Rejoindre votre réseau, pas à pas") +
 STEPS([("Connect the FM-1 to the computer by USB and open the Guru-600 editor (chapter {ch:editor}).",
         "Branchez le FM-1 à l'ordinateur en USB et ouvrez l'éditeur Guru-600 (chapitre {ch:editor})."),
        ("Go to <b>SETTINGS</b>. In the SYSTEM box, on the FM-1 row, click <b>WI-FI &amp; LINK</b>.",
         "Allez dans <b>RÉGLAGES</b>. Dans la case SYSTÈME, sur la ligne FM-1, cliquez sur <b>WI-FI &amp; LINK</b>."),
        ("Type the network's name <b>exactly</b>, with its capitals and its spaces, then its password.",
         "Tapez le nom du réseau <b>exactement</b>, avec ses majuscules et ses espaces, puis son mot de passe."),
        ("Click <b>JOIN</b>. The window shows JOINING, then the network's name and the address the FM-1 received. MENU › NETWORK shows the same.",
         "Cliquez sur <b>REJOINDRE</b>. La fenêtre affiche JOINING, puis le nom du réseau et l'adresse que le FM-1 a reçue. MENU › NETWORK affiche la même chose.")]) +
 LI([("The password goes to the FM-1 through the USB cable. The FM-1 keeps only a key made from it, never the password itself.",
      "Le mot de passe part au FM-1 par le câble USB. Le FM-1 n'en garde qu'une clé fabriquée à partir de lui, jamais le mot de passe lui-même."),
     ("The FM-1 keeps up to four networks. <b>FORGET NETWORKS</b>, in the same window, erases them all.",
      "Le FM-1 garde jusqu'à quatre réseaux. <b>OUBLIER LES RÉSEAUX</b>, dans la même fenêtre, les efface tous."),
     ("The window's OFF, JOIN and HOTSPOT buttons do the same as MENU › NETWORK › WIFI.",
      "Les boutons OFF, JOIN et HOTSPOT de la fenêtre font la même chose que MENU › NETWORK › WIFI.")]) +
 H4("The WI-FI &amp; LINK window", "La fenêtre WI-FI &amp; LINK") +
 LI([("<b>SCAN</b>: the FM-1 listens for the 2.4 GHz networks around it, and the list shows them from the strongest to the weakest, with their signal bars and a padlock when they are protected. A click on a network fills NETWORK: no typing mistake. Networks the FM-1 cannot join (WPA3 only, or company networks) are grayed out and marked <b>not supported</b>.",
      "<b>SCANNER</b> : le FM-1 écoute les réseaux 2,4 GHz qui l'entourent, et la liste les affiche du plus fort au plus faible, avec leurs barres de signal et un cadenas quand ils sont protégés. Un clic sur un réseau remplit RÉSEAU : pas d'erreur de frappe. Les réseaux que le FM-1 ne peut pas rejoindre (WPA3 seul, ou réseaux d'entreprise) sont grisés et marqués <b>non pris en charge</b>."),
     ("The <b>eye</b> at the end of the PASSWORD field shows the password in clear, to check it.",
      "L'<b>œil</b> au bout du champ MOT DE PASSE affiche le mot de passe en clair, pour le vérifier."),
     ("After JOIN, a progress bar follows the connection: Looking for…, Connecting to…, then <b>Connected</b> and the address, in green, or <b>Not connected</b> and the reason, in red. After 90 seconds, the window suggests checking the password: some routers take one or two minutes to let a new device in.",
      "Après REJOINDRE, une barre de progression suit la connexion : Recherche de…, Connexion à…, puis <b>Connecté</b> et l'adresse, en vert, ou <b>Non connecté</b> et la raison, en rouge. Au bout de 90 secondes, la fenêtre invite à vérifier le mot de passe : certaines box mettent une à deux minutes à accepter un nouvel appareil."),
     ("<b>No answer from the FM-1</b>: it is switched off, not connected by USB, or its firmware is older than the Guru-600 1.7.",
      "<b>Pas de réponse du FM-1</b> : il est éteint, pas branché en USB, ou son firmware est antérieur au Guru-600 1.7."),
     ("While the window is open, the editor pauses its other exchanges with the FM-1; they resume when you close it.",
      "Tant que la fenêtre est ouverte, l'éditeur suspend ses autres échanges avec le FM-1 ; ils reprennent à sa fermeture.")]) +
 QA([("NETWORK shows NOT FOUND.", "NETWORK affiche NOT FOUND.",
      "The FM-1 does not see the network: it is in 5 GHz or 6 GHz, its name was typed differently (a capital, a space), or the FM-1 is too far from the router.",
      "Le FM-1 ne voit pas le réseau : il est en 5 GHz ou 6 GHz, son nom a été tapé autrement (une majuscule, une espace), ou le FM-1 est trop loin de la box."),
     ("NETWORK stays on JOINING.", "NETWORK reste sur JOINING.",
      "Some routers take a while to answer a new device: wait a minute. If it lasts, check the password and type it again.",
      "Certaines box mettent du temps à répondre à un nouvel appareil : patientez une minute. Si cela dure, vérifiez le mot de passe et tapez-le de nouveau."),
     ("The editor refuses the name or the password.", "L'éditeur refuse le nom ou le mot de passe.",
      "The name takes 1 to 32 characters, the password 8 to 63, without accents or special letters (é, ñ, ü…). If your network uses them, give the FM-1 another network, or use HOTSPOT.",
      "Le nom compte 1 à 32 caractères, le mot de passe 8 à 63, sans accents ni lettres spéciales (é, ñ, ü…). Si votre réseau en utilise, donnez un autre réseau au FM-1, ou utilisez HOTSPOT."),
     ("Connected to the FM-1's HOTSPOT, my phone has no internet.", "Connecté au HOTSPOT du FM-1, mon téléphone n'a plus internet.",
      "That is normal: the FM-1's network only carries Link. The phone gets internet back when it leaves it.",
      "C'est normal : le réseau du FM-1 ne sert qu'à Link. Le téléphone retrouve internet en le quittant.")]) +

 H3("MIDI over Wi-Fi and the editor without a cable", "Le MIDI par le Wi-Fi et l'éditeur sans câble") +
 P2("Once on a Wi-Fi network, the FM-1 looks for a <b>network MIDI session</b> there (Apple's RTP-MIDI): the one a Mac opens in Audio MIDI Setup, or an iPhone or iPad application that offers one. It joins the first it finds by itself. Then what the FM-1 plays goes to the session, what comes from the session plays the FM-1, and the Guru-600 editor works through it, with no USB cable.",
    "Une fois sur un réseau Wi-Fi, le FM-1 y cherche une <b>session MIDI réseau</b> (le RTP-MIDI d'Apple) : celle qu'ouvre un Mac dans Configuration audio et MIDI, ou une application d'iPhone ou d'iPad qui en propose une. Il rejoint de lui-même la première qu'il trouve. Ce que joue le FM-1 part alors vers la session, ce qui vient de la session fait jouer le FM-1, et l'éditeur Guru-600 fonctionne à travers elle, sans câble USB.") +
 P2("<b>Once:</b>", "<b>Une seule fois :</b>") +
 STEPS([("Put the FM-1 on your network: WIFI on JOIN (above).", "Mettez le FM-1 sur votre réseau : WIFI sur JOIN (ci-dessus)."),
        ("Open <b>Audio MIDI Setup</b> (Applications › Utilities), then the <b>MIDI Studio</b> menu › <b>Open MIDI Network Setup…</b>",
         "Ouvrez <b>Configuration audio et MIDI</b> (Applications › Utilitaires), puis le menu <b>Studio MIDI</b> › <b>Ouvrir les réglages de réseau MIDI…</b>"),
        ("Create a session of the RTP kind, switch it on, and let everyone connect to it (its connection policy).",
         "Cliquez sur <b>Créer une session</b> et choisissez <b>RTP</b>. Dans ses détails, cochez <b>Activé</b> et réglez <b>Politique de connexion</b> sur <b>Tout le monde</b>.")]) +
 P2("<b>Each time:</b>", "<b>À chaque fois :</b>") +
 STEPS([("Switch the FM-1 on, without the USB cable.", "Allumez le FM-1, sans le câble USB."),
        ("Wait a few seconds, the time it takes to connect: MENU › NETWORK › <b>MIDI</b> goes from SEARCHING to <b>CONNECTED</b>, and Guru-600 appears among the session's connected peers on the Mac.",
         "Attendez quelques secondes, le temps que la connexion se fasse : MENU › NETWORK › <b>MIDI</b> passe de SEARCHING à <b>CONNECTED</b>, et Guru-600 apparaît dans les <b>Pairs connectés</b> de la session sur le Mac."),
        ("Open the Guru-600 editor and click <b>CONNECT FM-1</b>.", "Ouvrez l'éditeur Guru-600 et cliquez sur <b>CONNECTER LE FM-1</b>.")]) +
 LI([("The editor may be opened first: click CONNECT FM-1 once the FM-1 is connected. Clicked too early, it says that the FM-1 is not in the network session yet: click again a few seconds later.",
      "L'éditeur peut être ouvert avant : cliquez sur CONNECTER LE FM-1 une fois le FM-1 connecté. Si vous cliquez trop tôt, il indique que le FM-1 n'est pas encore dans la session réseau : recliquez quelques secondes plus tard."),
     ("With the USB cable plugged in, the editor takes the USB first.", "Quand le câble USB est branché, l'éditeur passe d'abord par l'USB."),
     ("Screen links to the FM-1 by the USB cable; without a cable, use the emulator: it finds the FM-1 in the same network session by itself.",
      "Screen se relie au FM-1 par le câble USB ; sans câble, utilisez l'émulateur : il trouve le FM-1 de lui-même dans la même session réseau."),
     ("What a keyboard plugged into the FM-1's MIDI socket plays also goes to the session, as over Bluetooth (above).",
      "Ce que joue un clavier branché sur la prise MIDI du FM-1 part aussi vers la session, comme en Bluetooth (ci-dessus)."),
     ("<b>One editor at a time.</b> The FM-1 answers one request at a time: two editors open together (two browser tabs, or the application and a tab) lose answers, and disconnect.",
      "<b>Un seul éditeur à la fois.</b> Le FM-1 répond à une demande à la fois : deux éditeurs ouverts ensemble (deux onglets, ou l'application et un onglet) perdent des réponses, et se déconnectent."),
     ("MENU › NETWORK › MIDI: NO NETWORK (no Wi-Fi network), SEARCHING (no session found yet), INVITING (a session found, joining it), CONNECTED.",
      "MENU › NETWORK › MIDI : NO NETWORK (pas de réseau Wi-Fi), SEARCHING (pas encore de session trouvée), INVITING (une session trouvée, il la rejoint), CONNECTED."),
     ("The Wi-Fi delays a note by a few hundredths of a second, now and then by a tenth. That is fine for the editor and for playing loosely; to play tightly in time, the USB cable or Bluetooth MIDI are steadier.",
      "Le Wi-Fi retarde une note de quelques centièmes de seconde, parfois d'un dixième. Cela convient à l'éditeur et au jeu détendu ; pour jouer serré en rythme, le câble USB ou le Bluetooth MIDI sont plus réguliers.")]) +
 QA([("MIDI stays on SEARCHING.", "MIDI reste sur SEARCHING.",
      "No session is open on the network: on the Mac, check that the session is switched on and lets everyone connect, and that the Mac and the FM-1 are on the same network.",
      "Aucune session n'est ouverte sur le réseau : sur le Mac, vérifiez que la session est activée et accepte tout le monde, et que le Mac et le FM-1 sont sur le même réseau."),
     ("The editor connects, then says FM-1 disconnected.", "L'éditeur se connecte, puis indique FM-1 déconnecté.",
      "Close any other editor open on the computer (another tab, the application), then click CONNECT FM-1 again. A weak Wi-Fi signal can do it too: bring the FM-1 closer to the router.",
      "Fermez tout autre éditeur ouvert sur l'ordinateur (un autre onglet, l'application), puis recliquez sur CONNECTER LE FM-1. Un signal Wi-Fi faible peut aussi en être la cause : rapprochez le FM-1 de la box.")]) +
 H3("Ableton Link: playing in time", "Ableton Link : jouer en rythme") +
 P2("Link is a technology from Ableton. Every Link application on the same network shares one tempo, one beat and, if it wants, one start and one stop: Ableton Live, many applications on iPhone, iPad, Android and computers, DJ software. With CLK on LINK, the FM-1 joins them.",
    "Link est une technologie d'Ableton. Toutes les applications Link d'un même réseau partagent un même tempo, une même pulsation et, si elles le veulent, un même départ et un même arrêt : Ableton Live, de nombreuses applications sur iPhone, iPad, Android et ordinateur, des logiciels de DJ. Avec CLK sur LINK, le FM-1 se joint à elles.") +
 STEPS([("Put the FM-1 on the network of the other devices: WIFI on JOIN (your router), or WIFI on HOTSPOT and the other devices on the FM-1's network.",
         "Mettez le FM-1 sur le réseau des autres appareils : WIFI sur JOIN (votre box), ou WIFI sur HOTSPOT et les autres appareils sur le réseau du FM-1."),
        ("On the FM-1, go to <b>HOME › CLOCK</b> (HOME, then HOME again) and turn <b>KNOB 3 (CLK)</b> to <b>LINK</b>, the last value.",
         "Sur le FM-1, allez sur <b>HOME › CLOCK</b> (HOME, puis de nouveau HOME) et tournez <b>KNOB 3 (CLK)</b> jusqu'à <b>LINK</b>, la dernière valeur."),
        ("In the other application, switch Link on, and its <b>Start/Stop Sync</b> if it has one so that it follows PLAY and STOP.",
         "Dans l'autre application, activez Link, et sa synchronisation du départ et de l'arrêt (<b>Start/Stop Sync</b>) si elle en a une, pour qu'elle suive PLAY et STOP."),
        ("MENU › NETWORK › LINK shows how many devices play with the FM-1.",
         "MENU › NETWORK › LINK indique combien d'appareils jouent avec le FM-1.")]) +
 LI([("<b>The tempo</b> is everyone's: when the FM-1 joins a session, it takes its tempo. Turning BPM on the FM-1, or tapping it (TAP), changes the tempo of every device.",
      "<b>Le tempo</b> est celui de tous : quand le FM-1 rejoint une session, il prend son tempo. Tourner BPM sur le FM-1, ou le taper (TAP), change le tempo de tous les appareils."),
     ("<b>PLAY</b> starts the whole session. The FM-1, like the others, starts at the beginning of the <b>next bar</b>: a short wait, up to four beats, is normal.",
      "<b>PLAY</b> lance toute la session. Le FM-1, comme les autres, démarre au début de la <b>mesure suivante</b> : une courte attente, jusqu'à quatre temps, est normale."),
     ("<b>STOP</b> stops everyone, and a stop given by another device stops the FM-1.",
      "<b>STOP</b> arrête tout le monde, et un arrêt donné par un autre appareil arrête le FM-1."),
     ("<b>Alone</b> on the network, the FM-1 plays at its own tempo, as with CLK on INT: LINK shows ALONE.",
      "<b>Seul</b> sur le réseau, le FM-1 joue à son propre tempo, comme avec CLK sur INT : LINK affiche ALONE."),
     ("RESTART (GLO + PLAY) answers RESTART: CLK IS EXT, as with any outside clock.",
      "RESTART (GLO + PLAY) répond RESTART: CLK IS EXT, comme avec toute horloge extérieure.")]) +
 QA([("LINK shows NO NETWORK.", "LINK affiche NO NETWORK.",
      "The FM-1 has no Wi-Fi network: set WIFI to JOIN (with a network given in the editor) or to HOTSPOT.",
      "Le FM-1 n'a pas de réseau Wi-Fi : réglez WIFI sur JOIN (avec un réseau donné dans l'éditeur) ou sur HOTSPOT."),
     ("LINK shows ALONE although the other device is there.", "LINK affiche ALONE alors que l'autre appareil est là.",
      "Check that both are on the same network and that Link is on in the other application. Right after the FM-1 joins a router, some routers need one or two minutes before the devices find each other: wait, it comes by itself.",
      "Vérifiez que les deux sont sur le même réseau et que Link est activé dans l'autre application. Juste après que le FM-1 a rejoint une box, certaines box demandent une ou deux minutes avant que les appareils se trouvent : patientez, cela vient tout seul."),
     ("PLAY does nothing at once.", "PLAY ne fait rien tout de suite.",
      "With CLK on LINK, the start waits for the next bar of the session: up to four beats.",
      "Avec CLK sur LINK, le départ attend la mesure suivante de la session : jusqu'à quatre temps."),
     ("I want to play alone again.", "Je veux de nouveau jouer seul.",
      "Set CLK back to INT. The Wi-Fi can stay on: it does not disturb the FM-1.",
      "Remettez CLK sur INT. Le Wi-Fi peut rester allumé : il ne gêne pas le FM-1.")]))
