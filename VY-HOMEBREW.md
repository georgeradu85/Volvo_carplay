# VY Sensus · CarPlay 0.2.0 și AA 0.1.0

Două aplicații USB independente pentru Sensus IHU 3.2, cu Homebrew deja instalat. Fără launcher comun. Pachetele sunt ZIP pentru catalog, fără VBF. Beta-ul CarPlay Full și prototipul VY UI Preview rămân separate.

În Homebrew → Repositories → Add repository, introdu `georgeradu85/Volvo_carplay@vy-homebrew` pentru ramura de test. După integrarea în main folosește doar `georgeradu85/Volvo_carplay`. Adaugă o singură sursă. În Apps selectează separat aplicația dorită. Catalogul nu apare automat în Discover.

| Aplicație | ID provizoriu | Condiții |
|---|---|---|
| VY-CarPlay | 0x000000E7 | CarPlay nativ activ. Deschide aplicația înainte să conectezi iPhone-ul. |
| VY-AA | 0x000000E8 | Android Auto nativ activ. Oprește lansarea automată a aplicației native înainte de test. |

**Atenție** Software neoficial, fără garanție, care poate bloca sau defecta unitatea. Teste pe calculator, fără validare în mașină. Verifică dacă ID-urile sunt disponibile local. Nu instala VY-CarPlay alături de CarPlay Full, Lysview sau alte variante CarPlay Core. Evită dublarea Android Auto+. Nu rula ambele proiecții simultan. Testează doar staționat, câte o aplicație, cu harta din bord dezactivată. Oprește testul la probleme cu ecranul, camera, comenzile sau sunetul. Nu există o recuperare verificată pe hardware.

## VY-CarPlay 0.2.0 · 29 decembrie 2026

Pachetul păstrează ID-ul E7 și crește codul versiunii la 2. Pentru E7 0.1.0 folosește actualizarea din Homebrew. Versiunea anterioară rămâne în catalog. CarPlay Full original (DB) este o aplicație distinctă. Nu o păstra instalată alături de E7. Nu este necesar un nou VBF. VY-AA rămâne la 0.1.0, exclusiv USB.

Baza este [CarPlay Full 0.6.4-beta](README_RO.md) de nis057489. Am păstrat executabilul fără recompilare, redenumit VYCarPlay.exe, interfața QML și toate licențele. Manifestul și cele patru iconițe sunt VY. În interfață, în tile sau în jurnal poate apărea denumirea originală. Pentru exportul jurnalelor folosește folderul CarPlay-logs. Nu există un buton suplimentar de dezinstalare.

Harta experimentală din bord se activează din interfața originală. Testează întâi ecranul central, apoi separat harta. Afișarea Waze depinde de telefon și software. Varianta reîmpachetată nu a fost verificată pe mașină. Aplicația modifică temporar memoria procesului de proiecție. Nu presupune că o instalare reușită garantează stabilitatea.

Am verificat identitatea executabilului, fișierelor QML și licențelor față de pachetul DB din acest repo. SHA-256 executabil `a4656f07434d366fd6e19f7c2fbd97ec67175eb4d006591f2d97c145a7a93de1`. Vezi [proveniența, licențele și proiectele sursă](README_RO.md#credite-și-cod-sursă). Revizia sursă exactă pentru binarul 0.6.4-beta nu este confirmată.

## Arhiva și testele versiunilor 0.1.0

[Sursele versiunilor 0.1.0 ale ambelor programe](VY-Homebrew-0.1.0-sources.zip), cu licențe separate și scriptul pentru iconițe. Modificări din 28 decembrie 2026 pentru identitate, interfață, funcționare USB și teste. Utilizare personală necomercială.

- [CarPlay Core](https://github.com/nis057489/Sensus-CarPlay-Core/tree/3d1b95c6e1a59f01eed2b87fbe293bbe3781388b) · GPL 2.0, vezi cp/NOTICE.txt și cp/LICENSE.
- [Android Auto+](https://github.com/aaayd/SensusAndroidAutoPlus/tree/93e9860196d650f248c2351cb865b2ebbd9f1fd3) · GPL 3.0, vezi aa/THIRD-PARTY.md și aa/LICENSE.

În directorul surselor, cu Python 3.12, ziglang 0.17.1, Pillow, ImageMagick și DejaVu Sans Bold, rulează `python cp/build.py`, `python aa/build.py package` și `bash icons.sh`. Rezultatele sunt în directoarele build/pkg din fiecare proiect. Catalog verificat cu repo-tool.py din SPAppstore-SampleRepo. Scenariile ARM tile (CarPlay) și 1 pe A15 (Android Auto) folosesc periferice simulate. Testul QML CarPlay folosește Qt 6 pe PC.
