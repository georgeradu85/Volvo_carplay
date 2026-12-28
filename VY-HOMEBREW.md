# VY Sensus · 0.1.0 experimental

Două aplicații USB independente pentru Sensus IHU 3.2, cu Homebrew deja instalat. Fără launcher comun. Pachetele sunt ZIP pentru catalog, fără VBF. Beta-ul CarPlay Full și prototipul VY UI Preview rămân separate.

În Homebrew → Repositories → Add repository, introdu `georgeradu85/Volvo_carplay@vy-homebrew` pentru ramura de test. După integrarea în main folosește doar `georgeradu85/Volvo_carplay`. Adaugă o singură sursă. În Apps selectează separat aplicația dorită. Catalogul nu apare automat în Discover.

| Aplicație | ID provizoriu | Condiții |
|---|---|---|
| VY-CarPlay | 0x000000E7 | CarPlay nativ activ. Deschide aplicația înainte să conectezi iPhone-ul. |
| VY-AA | 0x000000E8 | Android Auto nativ activ. Oprește lansarea automată a aplicației native înainte de test. |

**Atenție** Software neoficial, fără garanție, care poate bloca sau defecta unitatea. Teste pe calculator, fără validare în mașină. Verifică dacă ID-urile sunt disponibile local. Nu instala VY-CarPlay alături de CarPlay Full, Lysview sau alte variante CarPlay Core. Evită dublarea Android Auto+. Nu rula ambele proiecții simultan. Testează doar staționat, câte o aplicație, cu harta din bord dezactivată. Oprește testul la probleme cu ecranul, camera, comenzile sau sunetul. Nu există o recuperare verificată pe hardware.

VY-CarPlay folosește Sensus-CarPlay-Core, nu binarul CarPlay Full 0.6.4-beta. Suportul depinde de versiunea DiPO. Aplicația modifică temporar memoria procesului de proiecție. Interfața VY nu oferă activarea hărții experimentale în bord. VY-AA este derivat din Android Auto+ 3.6.0 și folosește identitatea implicită publică din proiectul original. Wi-Fi dezactivat.

## Surse și verificări

[Surse complete pentru ambele programe](VY-Homebrew-0.1.0-sources.zip), cu licențe separate și scriptul pentru iconițe. Modificări din 28 decembrie 2026 pentru identitate, interfață, funcționare USB și teste. Utilizare personală necomercială.

- [CarPlay Core](https://github.com/nis057489/Sensus-CarPlay-Core/tree/3d1b95c6e1a59f01eed2b87fbe293bbe3781388b) · GPL 2.0, vezi cp/NOTICE.txt și cp/LICENSE.
- [Android Auto+](https://github.com/aaayd/SensusAndroidAutoPlus/tree/93e9860196d650f248c2351cb865b2ebbd9f1fd3) · GPL 3.0, vezi aa/THIRD-PARTY.md și aa/LICENSE.

În directorul surselor, cu Python 3.12, ziglang 0.17.1, Pillow, ImageMagick și DejaVu Sans Bold, rulează `python cp/build.py`, `python aa/build.py package` și `bash icons.sh`. Rezultatele sunt în directoarele build/pkg din fiecare proiect. Catalog verificat cu repo-tool.py din SPAppstore-SampleRepo. Scenariile ARM tile (CarPlay) și 1 pe A15 (Android Auto) folosesc periferice simulate. Testul QML CarPlay folosește Qt 6 pe PC.
