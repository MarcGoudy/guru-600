# Translation update brief (<xx> = your language code, <LANGUAGE> = its name)

Update the translations of the Guru-600 user guide (a Prophet-600 emulator firmware for the M-VAVE FM-1 synthesizer) into <LANGUAGE>.

Input: /Users/marcmasse/Documents/FM-1/p600/notice/tr_maj/<xx>.json — a list of {en, fr, old_en, old_translation}. "en" is the new English text, "fr" its French version (to help with meaning). When old_en is not empty, it is the previous English text and old_translation its <LANGUAGE> translation, already approved: start from it and change only what the new English changes (same words, same style, same terminology). When old_en is empty, translate the new text from scratch.

Output: write /Users/marcmasse/Documents/FM-1/p600/notice/tr_maj/<xx>.out.json, a JSON object {en: translation} with every "en" of the input as a key, copied byte for byte. Valid UTF-8 JSON (ensure_ascii=False); check it loads and has exactly the input's keys.

Rules:
- Keep every HTML tag and attribute exactly (<b>, <i>, <a href=...>) and every placeholder like {ch:editor} unchanged; keep URLs unchanged.
- On-screen labels stay in English: anything in capitals naming a page, button or setting (BACKUP, SAMPLES, SAVE A BACKUP TO THIS COMPUTER, RESTORE IT ON THE FM-1, CONNECT FM-1, USR3…), and the product names (Guru-600 editor = keep "Guru-600" and translate "editor" as the existing translations do; "Felucca web editor" as the existing translations say it; "Guru-600 Editor – Guide" stays as is).
- Terminology: follow /Users/marcmasse/Documents/FM-1/p600/notice/tr_<xx>.json (English → <LANGUAGE>, the whole approved guide).
Report only: the file written and any string you were unsure about.
