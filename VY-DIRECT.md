# VY 0.3.0 · un singur VBF, fără Homebrew (experimental)

[VY_v0.3.0.vbf](VY_v0.3.0.vbf?raw=true) instalează direct de pe stick, pe Sensus **IHU 3.2**, două iconițe. Alegi apăsând pe una:

| Iconiță | ID provizoriu | Ce trebuie să existe în mașină |
|---|---|---|
| VY-CarPlay | 0x000000E7 | CarPlay din fabrică, activ |
| VY-AA | 0x000000E8 | Android Auto din fabrică, activ, cu lansarea automată **oprită** |

Rulează doar una odată. Când o deschizi pe cealaltă, prima eliberează ecranul din bord și decodorul video, apoi se închide. Dacă nu se închide în 10 secunde, a doua nu pornește: așteaptă puțin și apasă din nou.

> [!CAUTION]
> Software neoficial, **neverificat în mașină**. Poate bloca sau defecta definitiv unitatea multimedia. Dezinstalarea din aplicație nu a fost încercată în mașină și nu există o recuperare verificată. Testează doar staționat și oprește-te dacă apar probleme cu ecranul, camera, sunetul sau comenzile.

## Ce se vede în bord (virtual cockpit)

| | VY-CarPlay | VY-AA |
|---|---|---|
| Harta telefonului, în mișcare | da, 30 de cadre pe secundă | da |
| Următorul viraj | cum îl desenează aplicația de navigație pe hartă | da, semn, distanță și stradă |
| Melodia | aplicația nu trimite nimic în plus | da |
| Pornit implicit | da, cu buton pe pagina aplicației | da, din Settings → Maps on the driver display |

În bord apare **harta**, nu întregul ecran CarPlay / Android Auto (meniuri, mesaje, aplicații): telefonul trimite pentru bord doar harta.

Condiții:

- ecranul de bord de 12,3 inch; pe cel de 8 inch harta nu apare;
- în mașină, afișajul din bord trebuie setat pe **hartă** (Settings → My Car → Displays → Driver Display Information → Show Map);
- la CarPlay, `DiPO.exe` trebuie să fie versiunea `4971FD1F`. Cu alta, pagina spune că harta nu este posibilă și CarPlay merge fără ea (`0F5D5C05`) sau deloc;
- la CarPlay, deschide aplicația **înainte** să conectezi iPhone-ul. Harta apare de la următoarea conectare;
- aplicația de navigație de pe telefon trebuie să știe să deseneze pe al doilea ecran.

Dacă unitatea cade de două ori la conectare cu harta CarPlay pornită, harta se oprește singură.

## Instalare

1. Dezinstalează CarPlay Full, Lysview și Android Auto+, dacă le ai ([cum](#dezinstalare)). VY-CarPlay / VY-AA mai vechi nu trebuie scoase: VBF-ul le scrie peste, dar ține-le închise în timpul instalării.
2. Stick FAT32, partiționat MBR, cu **un singur** VBF: `VY_v0.3.0.vbf`.
3. Pe macOS, înainte de ejectare: `dot_clean -m /Volumes/VOLVO` (cu numele stickului tău).
4. Cu mașina staționată: introdu stickul, acceptă actualizarea Gracenote și nu o întrerupe.
5. Lasă stickul, încuie mașina circa cinci minute, descuie. Scoate stickul după ce apar cele două iconițe.

| | |
|---|---|
| Parte / revizie USB | 31667039 / DJ (după DG, DH și DI) |
| Mărime | 3124830 octeți |
| SHA-256 | `f03d3f46f1baa041e3b9e054a88df1ce5cc3b3c84d2670d456132f1c3878c410` |

Jurnale: CarPlay în `\HDD3\Qt\0x000000E7\data\out`, Android Auto în `\HDD3\vy\logs\VYAA`.

## Dezinstalare

**VY**, fiecare aplicație separat, cu mașina parcată și telefonul deconectat:

- VY-CarPlay: pe tot ecranul, butonul **Uninstall** din dreapta sus, apoi încă o dată **Uninstall**.
- VY-AA: Settings → Advanced → **Uninstall**, apoi încă o dată **Uninstall**.

Aplicația dă înapoi ecranul din bord, se închide și cere managerului de aplicații al mașinii (QtArbiter) să o șteargă cu tot cu setări. Iconița ar trebui să dispară fără restart. Dacă mașina refuză, aplicația rămâne, iar la următoarea deschidere butonul spune asta și poți încerca din nou. Cererea este cea pe care o folosește Homebrew, care a șters așa alte aplicații într-o mașină cu IHU 3.2. Ca o aplicație să se șteargă **pe ea însăși** nu a fost încercat decât în emulator. Jurnalele din `\HDD3\vy\logs` rămân.

**Aplicații instalate prin Homebrew**: din Homebrew, lista aplicațiilor instalate → Uninstall.

**CarPlay Full, Lysview sau altele instalate direct din VBF**: nu există o metodă verificată. Homebrew nu șterge ce nu a instalat el, iar VY le lasă neatinse. Nu se știe dacă resetarea la setările din fabrică le șterge.

## Compilare

Python 3.9 sau mai nou. Nu trebuie nici Homebrew (brew), nici Xcode, nici ImageMagick; compilatorul vine din pachetul Python `ziglang`.

```bash
python3 -m venv .venv && .venv/bin/pip install ziglang==0.17.1 pillow
.venv/bin/python vy/build.py DJ
```

Rezultatul: `vy/build/VY_v0.3.0.vbf`. Pentru o nouă instalare folosește litere mai mari (DK, DL ...).

## Modificări

0.3.0: buton de dezinstalare în ambele aplicații ([vy/shared/removal.h](vy/shared/removal.h)).

0.2.0, față de 0.1.0:

- un VBF comun în locul catalogului Homebrew ([vy/build.py](vy/build.py));
- predarea între cele două programe ([vy/shared/handover.h](vy/shared/handover.h));
- harta CarPlay din bord: în 0.1.0 codul exista, dar comenzile paginii nu mai ajungeau la el. Acum e legată și pornită de la prima deschidere;
- jurnalele VY-AA nu mai folosesc folderul Homebrew.

## Surse și licențe

- [vy/cp](vy/cp): [CarPlay Core](https://github.com/nis057489/Sensus-CarPlay-Core/tree/3d1b95c6e1a59f01eed2b87fbe293bbe3781388b), GPL 2.0 ([NOTICE](vy/cp/NOTICE.txt)).
- [vy/aa](vy/aa): [Android Auto+](https://github.com/aaayd/SensusAndroidAutoPlus/tree/93e9860196d650f248c2351cb865b2ebbd9f1fd3), GPL 3.0 ([THIRD-PARTY](vy/aa/THIRD-PARTY.md)).

Sunt două programe separate în același VBF, nu unul singur: cele două licențe GPL nu permit distribuirea lor legate într-un singur executabil. Uneltele din `ihu/` sunt sub PolyForm Noncommercial. Doar pentru uz personal, necomercial. Fără legătură cu Volvo, Apple sau Google.
