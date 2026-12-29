# VY 0.4.0 · un singur VBF, fără Homebrew (experimental)

[VY_v0.4.0.vbf](VY_v0.4.0.vbf?raw=true) instalează direct de pe stick, pe Sensus **IHU 3.2**, două iconițe. Alegi apăsând pe una:

| Iconiță | ID provizoriu | Ce trebuie să existe în mașină |
|---|---|---|
| VY-CarPlay | 0x000000E7 | CarPlay din fabrică, activ |
| VY-AA | 0x000000E8 | Android Auto din fabrică, activ, cu lansarea automată **oprită** |

Rulează doar una odată. Când o deschizi pe cealaltă, prima eliberează ecranul din bord și decodorul video, apoi se închide. Dacă nu se închide în 10 secunde, a doua nu pornește: așteaptă puțin și apasă din nou.

> [!CAUTION]
> Software neoficial. Instalarea a mers într-o mașină cu IHU 3.2 (0.3.0), dar **schimbările din 0.4.0 au fost încercate doar în emulator**. Poate bloca sau defecta definitiv unitatea multimedia și nu există o recuperare verificată. Testează doar staționat și oprește-te dacă apar probleme cu ecranul, camera, sunetul sau comenzile.

## Ce se vede în bord (virtual cockpit)

| | VY-CarPlay | VY-AA |
|---|---|---|
| Harta telefonului, în mișcare | da, 30 de cadre pe secundă | da |
| Următorul viraj | cum îl desenează aplicația de navigație pe hartă | da, semn, distanță și stradă |
| Melodia | aplicația nu trimite nimic în plus | da |
| Pornit implicit | **nu**; din butonul de pe pagina aplicației | harta **nu**: Settings → Maps on the driver display; virajul și melodia da |

În bord apare **harta**, nu întregul ecran CarPlay / Android Auto (meniuri, mesaje, aplicații): telefonul trimite pentru bord doar harta.

Condiții:

- ecranul de bord de 12,3 inch; pe cel de 8 inch harta nu apare;
- în mașină, afișajul din bord trebuie setat pe **hartă** (Settings → My Car → Displays → Driver Display Information → Show Map);
- la CarPlay, `DiPO.exe` trebuie să fie versiunea `4971FD1F`. Cu alta, pagina spune că harta nu este posibilă și CarPlay merge fără ea (`0F5D5C05`) sau deloc;
- la CarPlay, deschide aplicația **înainte** să conectezi iPhone-ul. Harta apare de la următoarea conectare;
- aplicația de navigație de pe telefon trebuie să știe să deseneze pe al doilea ecran.

Dacă unitatea cade de două ori la conectare cu harta CarPlay pornită, harta se oprește singură.

Harta este un al doilea video, decodat pe procesor, și poate încetini aplicația. Încearcă întâi fără ea.

## Viteza în VY-AA

La prima conectare aplicația cere 30 de cadre pe secundă și încearcă memoria comună cu imagini de probă care nu se văd. Dacă ies corect și merge bine 100 de imagini, **de la următoarea conectare** cere 60. Dacă nu, rămâne la metoda veche, cu 30. Dacă la 60 imaginea întârzie constant peste 120 ms, revine singură la 30. Alegerea se poate schimba din Settings → FPS.

## Instalare

1. Dezinstalează CarPlay Full, Lysview și Android Auto+, dacă le ai ([cum](#dezinstalare)). VY-CarPlay / VY-AA mai vechi nu trebuie scoase: VBF-ul le scrie peste, dar ține-le închise în timpul instalării.
2. Stick FAT32, partiționat MBR, cu **un singur** VBF: `VY_v0.4.0.vbf`.
3. Pe macOS, înainte de ejectare: `dot_clean -m /Volumes/VOLVO` (cu numele stickului tău).
4. Cu mașina staționată: introdu stickul, acceptă actualizarea Gracenote și nu o întrerupe.
5. Lasă stickul, încuie mașina circa cinci minute, descuie. Scoate stickul după ce apar cele două iconițe.

| | |
|---|---|
| Parte / revizie USB | 31667039 / DK (după DG, DH, DI și DJ) |
| Mărime | 3131958 octeți |
| SHA-256 | `334e0d8f2192c0afee83707a37fc3e799e6f8241458f37a88385acdba464a5d9` |

## Jurnale

Dacă ceva merge greu, pune pe un stick două foldere goale, `VYCarPlay-logs` și `VYAA-logs`. Conectează stickul, folosește aplicația câteva minute, apoi scoate-l. Aplicațiile copiază acolo jurnalele lor. La Android Auto, liniile `[speed]` arată câte imagini au venit, au fost decodate și desenate pe secundă și cu ce întârziere.

În mașină, ele stau în `\HDD3\Qt\0x000000E7\data\out` și `\HDD3\vy\logs\VYAA`.

## Dezinstalare

**VY**: din meniul mașinii, ca orice aplicație instalată, fiecare aplicație separat. A fost făcut într-o mașină cu IHU 3.2. Butonul **Uninstall** din 0.3.0 a fost scos.

**Aplicații instalate prin Homebrew**: din Homebrew, lista aplicațiilor instalate → Uninstall.

**CarPlay Full, Lysview sau altele instalate direct din VBF**: încearcă tot din meniul mașinii; pentru ele nu am o confirmare.

## Compilare

Python 3.9 sau mai nou. Nu trebuie nici Homebrew (brew), nici Xcode, nici ImageMagick; compilatorul vine din pachetul Python `ziglang`.

```bash
python3 -m venv .venv && .venv/bin/pip install ziglang==0.17.1 pillow
.venv/bin/python vy/build.py DK
```

Rezultatul: `vy/build/VY_v0.4.0.vbf`. Pentru o nouă instalare folosește litere mai mari (DL, DM ...).

## Modificări

0.4.0, pentru că în mașină aplicațiile se mișcau greu:

- ambele: harta din bord este oprită până o pornești tu. Prima deschidere după actualizare o oprește o dată, chiar dacă era pornită;
- VY-AA: decodorul nu mai ține o imagine în urmă, iar imaginea nouă se desenează când sosește, nu la următoarea verificare de 20 ms;
- VY-AA: imaginile ajung la placa grafică prin memorie comună, cu o copiere în loc de două ([vy/aa/src/share.c](vy/aa/src/share.c));
- VY-AA: 60 de cadre pe secundă în loc de 30, după ce memoria comună s-a dovedit bună;
- VY-AA: viteza se scrie în jurnal, iar jurnalele se pot copia pe stick;
- butonul de dezinstalare a fost scos.

0.3.0: buton de dezinstalare în ambele aplicații.

0.2.0, față de 0.1.0:

- un VBF comun în locul catalogului Homebrew ([vy/build.py](vy/build.py));
- predarea între cele două programe ([vy/shared/handover.h](vy/shared/handover.h));
- harta CarPlay din bord: în 0.1.0 codul exista, dar comenzile paginii nu mai ajungeau la el. Acum e legată și pornită de la prima deschidere;
- jurnalele VY-AA nu mai folosesc folderul Homebrew.

## Surse și licențe

- [vy/cp](vy/cp): [CarPlay Core](https://github.com/nis057489/Sensus-CarPlay-Core/tree/3d1b95c6e1a59f01eed2b87fbe293bbe3781388b), GPL 2.0 ([NOTICE](vy/cp/NOTICE.txt)).
- [vy/aa](vy/aa): [Android Auto+](https://github.com/aaayd/SensusAndroidAutoPlus/tree/93e9860196d650f248c2351cb865b2ebbd9f1fd3), GPL 3.0 ([THIRD-PARTY](vy/aa/THIRD-PARTY.md)).

Sunt două programe separate în același VBF, nu unul singur: cele două licențe GPL nu permit distribuirea lor legate într-un singur executabil. Uneltele din `ihu/` sunt sub PolyForm Noncommercial. Doar pentru uz personal, necomercial. Fără legătură cu Volvo, Apple sau Google.
