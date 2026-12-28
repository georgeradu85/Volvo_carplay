# VY — pentru Volvo Sensus

[English](VY-README.md) · [Installer VY pentru test](VY_v0.1.0-ui-preview.vbf?raw=true) · [Arhivă cod sursă](VY_v0.1.0-source.zip?raw=true)

![Interfața VY, randată pe calculator cu Qt 6](VY-preview.png)

## Stadiu: 0.1.0 prototip UI — fără proiecția telefonului

VY este un proiect experimental, necomercial, cu obiectivul de a oferi un singur icon pentru Apple CarPlay și Android Auto pe unitățile Sensus compatibile. Acest prototip implementează doar selecția și memorarea. Butoanele **nu pornesc încă CarPlay sau Android Auto**. Nu există detectarea automată a telefonului. VY nu instalează, modifică sau pornește niciun motor de proiecție.

- Un singur icon VY, cu un steguleț suedez discret.
- Două opțiuni manuale; ultima alegere este salvată în directorul propriu de date.
- Package ID provizoriu separat: `0x000000E0`, diferit de CarPlay Full (`0x000000DB`) și Android Auto+ (`0x000000DA`).
- Verifică dacă E0 nu este deja ocupat pe unitatea ta înainte de instalare. Nu avem un inventar oficial complet al tuturor ID-urilor Volvo.
- Nu există o procedură de dezinstalare/recuperare standalone validată.

> [!WARNING]
> Aplicația nativă Windows CE este nouă și testată doar offline. Compilarea, simularea desktop și verificarea VBF-ului nu garantează funcționarea în siguranță pe mașină. Software-ul neoficial poate defecta unitatea multimedia. Nu instala dacă nu accepți riscul. Testează doar cu mașina staționată. Nu folosi pe sisteme Google sau unități IHU neverificate.

## Test controlat (doar IHU 3.2 Sensus)

1. Salvează datele de pe stick și pregătește FAT32/MBR. Copiază la rădăcină doar `VY_v0.1.0-ui-preview.vbf`, nu și installerul CarPlay Full.
2. Pe macOS, înainte de ejectare, folosește `dot_clean -m /Volumes/VOLVO` (înlocuiește VOLVO cu numele volumului).
3. Cu mașina staționată, urmează [procedura de instalare USB a proiectului original](https://github.com/aaayd/SPAppstore#install). Acceptă actualizarea Gracenote doar dacă dorești să instalezi acest prototip experimental.
4. După finalizare, lasă stickul conectat, încuie mașina și așteaptă aproximativ cinci minute. Descuie, caută VY în lista aplicațiilor Sensus și scoate stickul după apariția aplicației.
5. Deschide VY și alege Apple CarPlay sau Android Auto. Interfața trebuie să confirme salvarea. Închide și redeschide VY: opțiunea memorată trebuie evidențiată. Repetă după ce unitatea a intrat complet în repaus.
6. Verifică dacă aplicația CarPlay Full, camerele, sunetul și comenzile Sensus funcționează normal, independent de VY. Oprește testul dacă observi anomalii. Nu lansa VY în mers.

Dacă unitatea refuză VBF-ul, de exemplu afișează existența unei versiuni mai noi, oprește-te și notează mesajul. Nu forța downgrade-ul și nu crește orbește versiunea.

| Element | Valoare |
|---|---|
| Versiune | 0.1.0-ui-preview |
| ID aplicație | 0x000000E0 (provizoriu) |
| Pachet USB / revizie | 31667039 / DH |
| Dimensiune | 59.002 octeți |
| SHA-256 | `7b75009022c8cd049abe7ea1bdd1d4d8eb0dd109da6da01f4b9fba923b810aa4` |

Installerul scrie numai în căile aplicației/datelor E0 și în iconițele aferente E0. Nu scrie în DA sau DB. Revizia USB folosește același identificator de instalare Gracenote ca alte aplicații comunitare; actualizările USB viitoare pot necesita o revizie mai mare acceptată.

## Verificări realizate

- Executabil ARM Windows CE compilat cu toolchain derivat din OpenIHU. Verificările PE pentru relocări, importuri și instrucțiuni au trecut.
- VBF despachetat din nou și comparat octet cu octet; toate cele 13 destinații, checksum-urile și offseturile verificate.
- Logica nativă de memorare testată cu fișiere simulate: stare absentă/coruptă, ambele selecții, erori de scriere și flush, recitire.
- Test UI desktop Qt 6: ambele butoane emit semnalul corect; interfața ascunsă ignoră selecția. Imaginea este o simulare pe calculator, **nu** o fotografie de pe mașină.
- Niciun test fizic pe Sensus Qt 5.1 sau unitate IHU nu a fost realizat.

## Compilare și pașii următori

Arhiva de surse include QML, shell nativ Windows CE, memorarea selecției, instrumentele VBF, sursa logo-ului, testele și licențele. Dezarhivează și rulează din director:

```bash
python -m pip install ziglang pillow
python tools/make-icons.py
python build.py DH
```

Rezultat: `build/car/VY_v0.1.0-ui-preview.vbf`. Am folosit ziglang 0.17.1. Test local de memorare (cu g++):

```bash
g++ -std=c++17 -DVY_HOST_TEST view/choice.cpp tests/test_choice.cpp -o test-choice
./test-choice
```

Test desktop QML după compilare:

```bash
python -m pip install PySide6-Essentials
QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software python tests/test_qml.py
```

În continuare: obținem și verificăm sursele CarPlay Core corespunzătoare, dezvoltăm comutarea celor două motoare cu respectarea QtArbiter, eliberarea resurselor și excluderea sesiunilor concurente, apoi testăm fiecare motor cu mașina oprită din mers. Lansarea directă a executabilelor existente nu este o integrare validată. În etapa aceasta nu implementăm autostart sau detectarea telefonului.

## Credite și licențe

Interfața VY, logo-ul și memorarea sunt noi. Shell-ul nativ și instrumentele de build/împachetare sunt adaptate din [Fuel/SPAppstore](https://github.com/aaayd/SPAppstore) de aaayd, sub PolyForm Noncommercial 1.0.0, cu SDK MIT [OpenIHU](https://github.com/x119/OpenIHU) și cercetarea HMI [sensus-sdk](https://github.com/sls13n/sensus-sdk). Arhiva sursă păstrează licențele și notificările. Proiectul nu este afiliat Volvo, Apple sau Google. Installerul CarPlay Full deja publicat este separat și neschimbat.
