# How likely each instrument is in a Baroque orchestra

Made by `learn/instruments.py` from 1074 scorings. Two different questions, two answers: is the instrument in the piece at all (1), and what does a given chair in the band hold (3).

**In short:** two violin parts and continuo nearly always, a viola nearly always; oboes in a third of the orchestral works; flutes and bassoons with a part of their own in a quarter and a sixth;
trumpets in one of eleven, horns and timpani in one of seventeen. In a band of players, about four chairs in ten are violins.
The winds are **not independent**: trumpets bring timpani and oboes, horns shut trumpets out, and the key decides much. So a band is drawn whole (`Players.drawBand`), never instrument by instrument.

## 1. The chance that a work has the instrument (%)

With 90 % intervals, each group drawn towards the mean of the groups by the weight of 5 works. "All orchestral" weighs the kinds of orchestral music alike, because how long each list is, is chance.

| instrument | all orchestral | concerto, Vivaldi (549) | cantata, Bach (223) | vocal works, others (93) | sinfonia and others (83) | concerto, others (60) | chamber music (37) | suite and ouverture (29) |
|---|---|---|---|---|---|---|---|---|
| violin | **97** | 100 (100–100) | 98 (96–99) | 88 (82–93) | 99 (96–100) | 97 (92–99) | 88 (79–95) | 100 (96–100) |
| viola | **88** | 100 (100–100) | 97 (95–99) | 60 (51–68) | 87 (80–92) | 91 (85–96) | 25 (15–36) | 95 (88–99) |
| oboe | **32** | 10 (8–12) | 62 (56–67) | 19 (13–26) | 25 (17–32) | 12 (6–19) | 6 (2–13) | 64 (50–76) |
| flute (traverso or recorder) | **24** | 0 (0–1) | 0 (0–2) | 27 (20–34) | 33 (25–42) | 42 (32–52) | 27 (16–38) | 39 (26–53) |
| bassoon | **17** | 12 (9–14) | 17 (13–21) | 6 (3–10) | 14 (8–20) | 15 (9–23) | 4 (1–11) | 41 (28–55) |
| cello, a part of its own | **11** | 0 (0–0) | 0 (0–1) | 8 (4–13) | 32 (24–41) | 21 (13–30) | 23 (13–34) | 5 (1–12) |
| trumpet | **9** | 1 (0–2) | 27 (23–32) | 7 (3–11) | 7 (3–12) | 1 (0–3) | 1 (0–4) | 10 (3–20) |
| oboe d'amore | **6** | 0 (0–0) | 34 (29–39) | 0 (0–2) | 0 (0–2) | 0 (0–2) | 1 (0–4) | 1 (0–4) |
| traverso | **6** | 7 (5–9) | 26 (22–31) | 0 (0–2) | 0 (0–2) | 0 (0–2) | 1 (0–4) | 1 (0–4) |
| horn | **6** | 2 (1–3) | 19 (15–24) | 5 (2–10) | 0 (0–2) | 0 (0–2) | 1 (0–4) | 7 (2–15) |
| timpani | **6** | 0 (0–1) | 20 (16–24) | 1 (0–4) | 1 (0–4) | 0 (0–2) | 1 (0–4) | 10 (3–19) |
| violone | **4** | 0 (0–0) | 5 (3–8) | 0 (0–1) | 2 (0–6) | 14 (8–22) | 8 (2–15) | 0 (0–4) |
| cello, solo | **3** | 9 (7–11) | 9 (6–13) | 0 (0–1) | 0 (0–1) | 0 (0–2) | 0 (0–3) | 0 (0–4) |
| trombone | **2** | 0 (0–0) | 7 (4–10) | 0 (0–1) | 0 (0–1) | 0 (0–2) | 0 (0–3) | 6 (1–14) |
| recorder | **2** | 2 (1–3) | 10 (7–13) | 0 (0–1) | 0 (0–1) | 0 (0–2) | 0 (0–3) | 0 (0–3) |
| oboe da caccia | **2** | 0 (0–0) | 11 (7–14) | 0 (0–1) | 0 (0–1) | 0 (0–2) | 0 (0–2) | 0 (0–3) |
| taille | **2** | 0 (0–0) | 10 (7–13) | 0 (0–1) | 0 (0–1) | 0 (0–2) | 0 (0–2) | 0 (0–3) |
| obbligato organ | **2** | 2 (1–2) | 5 (3–8) | 1 (0–3) | 1 (0–4) | 0 (0–2) | 0 (0–2) | 0 (0–3) |
| viola da gamba | **1** | 0 (0–1) | 2 (1–4) | 3 (1–6) | 0 (0–1) | 2 (0–5) | 0 (0–2) | 0 (0–3) |
| clarinet | **1** | 1 (0–1) | 0 (0–0) | 4 (2–8) | 0 (0–1) | 0 (0–2) | 0 (0–2) | 3 (0–9) |
| cornett | **1** | 0 (0–0) | 5 (3–7) | 0 (0–1) | 0 (0–1) | 0 (0–2) | 0 (0–2) | 0 (0–3) |
| violoncello piccolo | **1** | 0 (0–0) | 5 (3–7) | 0 (0–1) | 0 (0–1) | 0 (0–2) | 0 (0–2) | 0 (0–3) |

What the numbers do not say:

- **The continuo** (a bass and a keyboard, often a lute) is in practically every work. The lists name it so unevenly that it is left out of the table.
- **Bassoon, cello and violone** played the bass without being named. Their shares are those of parts of their own: a lower bound for their sound.
- **"Flute"** is not told apart in the third source: traverso and recorder are separate only for Bach and Vivaldi.
- Bach and Vivaldi are most of the sample (each counts as one kind). France, England, Spain and the time before 1690 are thin: read those columns by their intervals.
- An instrument in a cantata may play in one movement only.

## 2. What depends on what

**Given one instrument, the chance of another (Bach's cantatas, %; the number of works beside the name):**

| given | trumpet | timpani | horn | oboe | oboe d'amore | traverso | recorder | bassoon | trombone |
|---|---|---|---|---|---|---|---|---|---|
| trumpet (62) |  | 65 | 5 | 79 | 39 | 34 | 13 | 29 | 3 |
| timpani (45) | 88 |  | 14 | 81 | 38 | 44 | 9 | 33 | 5 |
| horn (44) | 8 | 14 |  | 59 | 43 | 32 | 7 | 9 | 11 |
| oboe (139) | 35 | 27 | 19 |  | 22 | 24 | 9 | 19 | 8 |
| oboe d'amore (77) | 31 | 22 | 25 | 40 |  | 40 | 4 | 14 | 5 |
| traverso (60) | 35 | 33 | 23 | 57 | 51 |  | 7 | 9 | 5 |
| recorder (22) | 36 | 18 | 14 | 55 | 15 | 19 |  | 22 | 9 |
| bassoon (38) | 46 | 39 | 11 | 71 | 29 | 14 | 13 |  | 3 |
| trombone (16) | 14 | 13 | 30 | 68 | 26 | 20 | 12 | 7 |  |

**By key (all orchestral works, %):**

| key (works) | trumpet | timpani | horn | oboe | oboe d'amore | traverso | recorder | bassoon | trombone |
|---|---|---|---|---|---|---|---|---|---|
| D major (133) | 26 | 22 | 5 | 31 | 19 | 21 | 3 | 15 | 1 |
| C major (107) | 16 | 9 | 1 | 28 | 3 | 4 | 6 | 21 | 0 |
| F major (92) | 4 | 0 | 18 | 31 | 2 | 10 | 5 | 25 | 1 |
| G major (70) | 6 | 4 | 14 | 20 | 12 | 21 | 3 | 13 | 0 |
| G minor (67) | 3 | 0 | 6 | 41 | 3 | 10 | 7 | 13 | 2 |
| Bb major (64) | 1 | 2 | 3 | 16 | 0 | 2 | 0 | 10 | 2 |
| A major (53) | 4 | 2 | 7 | 7 | 16 | 8 | 0 | 3 | 2 |
| D minor (50) | 4 | 0 | 4 | 20 | 2 | 8 | 6 | 10 | 4 |
| E minor (37) | 6 | 3 | 3 | 27 | 15 | 13 | 8 | 14 | 14 |
| A minor (35) | 1 | 1 | 8 | 31 | 6 | 6 | 3 | 17 | 3 |
| C minor (29) | 1 | 1 | 7 | 27 | 1 | 1 | 3 | 5 | 0 |
| B minor (28) | 7 | 1 | 7 | 13 | 34 | 23 | 4 | 8 | 0 |
| E major (23) | 1 | 4 | 8 | 12 | 19 | 9 | 1 | 6 | 0 |
| Eb major (19) | 2 | 1 | 5 | 9 | 2 | 2 | 5 | 7 | 0 |

D major (and C) for trumpets and timpani, F and G for horns, the sharp keys (B minor, A, E, D) for the oboe d'amore, the flat ones and G minor for the ordinary oboe: the instruments' own tunings, seen from the scores.

**The scorings used most:**
- concerto, Vivaldi: viola, 3 violins (261); viola, 2 violins (62); bassoon, viola, 2 violins (39); solo cello, viola, 2 violins (28)
- cantata, Bach: 2 oboe d'amores, viola, 2 violins (9); 2 oboes, viola, 2 violins (8); oboe, viola, 2 violins (8); horn, 2 oboes, viola, 2 violins (5)
- vocal works, others: viola, 2 violins (20); 2 violins (14); 2 oboes, viola, 2 violins (5)
- sinfonia and others: viola, 2 violins (22); cello part, flute (traverso or recorder), viola, 2 violins (8); cello part, viola, 2 violins (5); 2 oboes, viola, 2 violins (4)
- concerto, others: viola, 2 violins (9); flute (traverso or recorder), viola, 2 violins (6); viola, 3 violins (4); flute (traverso or recorder), viola, 2 violins, violone (4)
- chamber music: violin (7); 2 violins (6); cello part, 2 violins (4); 2 violins, violone (3)
- suite and ouverture: viola, 2 violins (5); bassoon, flute (traverso or recorder), 2 oboes, 2 violas, violin (2); 2 violas, violin (2); 2 oboes, viola, 2 violins (2)

## 3. The chance that a chair holds the instrument (%)

From numbers of players that are documented. "Mean" weighs the seven rows alike. Keyboards are not counted.

| band | violin | viola | cello | violone | oboe | flute | bassoon | horn | trumpet | timpani | lute | players |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| **mean** | **39** | **17** | **13** | **7** | **8** | **4** | **6** | **1** | **3** | **1** | **1** |  |
| [Bach's wish, Leipzig 1730 (Entwurff; middle of his ranges)](https://revistas.usp.br/revistadatulha/article/download/146610/148173) | 23 | 18 | 9 | 5 | 11 | 9 | 7 |  | 14 | 5 |  | 22 |
| [Quantz 1752, small (4 violins)](https://archive.org/details/10527689bsb) | 57 | 14 | 14 | 14 |  |  |  |  |  |  |  | 7 |
| [Quantz 1752, middle (8 violins)](https://archive.org/details/10527689bsb) | 40 | 10 | 10 | 10 | 10 | 10 | 10 |  |  |  |  | 20 |
| [Quantz 1752, large (12 violins)](https://archive.org/details/10527689bsb) | 36 | 9 | 12 | 6 | 12 | 12 | 9 |  |  |  | 3 | 33 |
| [Handel's opera, London about 1720](https://en.wikipedia.org/wiki/Royal_Academy_of_Music_(company)) | 50 | 6 | 12 | 6 | 12 |  | 9 |  | 3 |  | 3 | 34 |
| [Handel's Messiah, Foundling Hospital 1754](https://en.wikipedia.org/wiki/Messiah_(Handel)) | 39 | 13 | 8 | 5 | 11 |  | 11 | 5 | 5 | 3 |  | 38 |
| [The 24 Violons du Roi, Paris (five parts: 6, 4, 4, 4, 6)](https://cmbv.fr/en/node/5026) | 25 | 50 | 25 |  |  |  |  |  |  |  |  | 24 |

Read from: Bach's wish, Leipzig 1730: a complete Portuguese translation; Quantz 1752, small: the German text; Quantz 1752, middle: the German text; Quantz 1752, large: the German text; Handel's opera, London about 1720: a modern summary; so few violas want a second source; Handel's Messiah, Foundling Hospital 1754: a modern summary; Anthony Hicks counts 14 violins and 6 violas; The 24 Violons du Roi, Paris: a modern summary; the basses are basses de violon, larger than a cello.

What Bach had in 1730, by the same document, was eight town musicians: the posts he names as filled are two trumpets, two violins, two oboes and a bassoon; pupils and students filled the rest. Corelli's Roman bands kept a steady
proportion whatever their size: about half violins, a third basses, a sixth violas ([payment lists as studied by Piperno](https://researchcatalogue.net/view/2064153/2064254)).
Not found with a source I could open: the Paris Opéra, Dresden, Berlin, Köthen and the Pietà in numbers by part.

## Sources

[Bach's cantatas](https://en.wikipedia.org/wiki/List_of_Bach_cantatas) and [Vivaldi's works](https://en.wikipedia.org/wiki/List_of_compositions_by_Antonio_Vivaldi) (Wikipedia; lost and doubtful works left out as marked there);
[BMdataset](https://zenodo.org/records/18723290) (71 composers, scores by baroquemusic.it; CC BY-NC-ND 4.0: only these counts are kept here).
