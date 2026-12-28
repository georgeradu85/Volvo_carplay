# Volvo Sensus — CarPlay pe tot ecranul (instalare directă prin USB)

> **Nou, experimental:** [VY 0.3.0](VY-DIRECT.md): CarPlay și Android Auto într-un singur VBF, fără Homebrew.

[🇬🇧 English](README.md) · [Descarcă installerul VBF](CarPlayF_v0.6.4-beta.vbf?raw=true)

Pachet experimental și neoficial pentru instalarea aplicației **CarPlay Full 0.6.4-beta** pe unități multimedia Volvo SPA cu Sensus compatibile. Nu necesită instalarea Homebrew. Este o reîmpachetare a aplicației comunității, nu o implementare nouă de CarPlay și nici firmware oficial Volvo.

> [!WARNING]
> Pachetul a trecut verificările de integritate și despachetare pe calculator, însă acest VBF standalone nu a fost validat fizic pe o mașină. Software-ul neoficial poate cauza blocări, restarturi repetate sau defectarea permanentă a unității multimedia. Nu există o procedură de dezinstalare standalone verificată sau o recuperare garantată. Instalezi pe propria răspundere; nu continua dacă nu îți asumi riscul.

## Compatibilitate

- Destinat modelelor Volvo SPA cu Sensus (înainte de Google Android Automotive), IHU **3.2** și Apple CarPlay activat din fabrică.
- Exemple: XC60, XC90, S60, V60, S90 și V90 compatibile. Confirmă unitatea multimedia și versiunea software CarPlay, nu doar anul mașinii.
- Versiunea beta originală include suport redus pentru IHU 3.0, însă acest VBF **nu este recomandat pe IHU 3.0/3.1**.
- Incompatibil cu sistemele bazate pe Google.
- Nu instala alături de Lysview sau alte aplicații bazate pe CarPlay Core: pot interfera.

CarPlay Full solicită telefonului o imagine mai mare, de până la 748 × 856 pixeli în loc de 748 × 480. Harta în instrumentarul de bord este experimentală, poate fi incompatibilă cu unele aplicații de navigație sau versiuni software și trebuie lăsată dezactivată la primele teste.

## Instalare

1. Salvează datele de pe stick. Formatează-l FAT32, cu tabelă de partiționare MBR. Formatarea șterge datele.
2. Descarcă [CarPlayF_v0.6.4-beta.vbf](CarPlayF_v0.6.4-beta.vbf?raw=true) și copiază doar acest fișier la rădăcina stickului.
3. Pe macOS, elimină fișierele ascunse AppleDouble înainte de ejectare (înlocuiește VOLVO cu numele volumului tău):
   ```bash
   dot_clean -m /Volumes/VOLVO
   ```
4. Cu mașina staționată, urmează [procedura proiectului original](https://github.com/nis057489/Sensus_Fullscreen_Carplay#2-install-it-from-the-usb-stick): introdu stickul, acceptă actualizarea Gracenote și așteaptă finalizarea, fără întreruperi.
5. Lasă stickul conectat, încuie mașina și așteaptă aproximativ cinci minute pentru intrarea în repaus a unității. Descuie și caută CarPlay Full în meniul de aplicații. Scoate stickul după apariția aplicației.
6. Prima dată, cu iPhone-ul deconectat, deschide CarPlay Full și apoi conectează telefonul. Lasă harta experimentală din bord oprită. Verifică camerele, sunetul, telefonul și comenzile Sensus cu mașina staționată.

În Windows, folosește un stick FAT32/MBR (o partiție de maximum 32 GB simplifică formatarea). Pe Mac, din Disk Utility alege Master Boot Record și MS-DOS (FAT). Pentru stickuri mai mari, recomandăm o partiție FAT32 de maximum 32 GB.

Dacă mașina afișează mesajul că este instalată o versiune mai nouă, oprește-te, nu repeta instalarea. Identificatorul pachetului USB este 31667039 și versiunea DG. Poate exista deja o versiune mai nouă; fișierele ascunse macOS pot provoca și ele un mesaj de eroare înșelător.

## Detalii și integritate

| Element | Valoare |
|---|---|
| Aplicație | CarPlay Full 0.6.4-beta |
| ID aplicație | 0x000000DB |
| Identificator instalare USB | 31667039 |
| Versiune USB | DG |
| Dimensiune | 632.366 octeți |
| SHA-256 | `bbd0357a7e5e570052adacae5cebab7305bc1abfdfd80547725b22c03fcb24a4` |

Verificare macOS:
```bash
shasum -a 256 CarPlayF_v0.6.4-beta.vbf
```
Verificare Windows PowerShell:
```powershell
Get-FileHash .\CarPlayF_v0.6.4-beta.vbf -Algorithm SHA256
```

Cele 16 fișiere originale ale aplicației au fost păstrate identic, octet cu octet. VBF-ul a fost despachetat din nou și au fost verificate toate cele 19 destinații, CRC-urile, offseturile și dimensiunile. Aceste verificări **nu** confirmă compatibilitatea reală cu mașina, siguranța sau absența unui comportament malițios.

## Credite și cod sursă

CarPlay Full este dezvoltat de [nis057489](https://github.com/nis057489/Sensus_Fullscreen_Carplay), pornind de la Lysview de Zephyre195 și contribuțiile comunității.

- [CarPlay Full — sursa originală](https://github.com/nis057489/Sensus_Fullscreen_Carplay)
- [CarPlay Core — sursa originală](https://github.com/nis057489/Sensus-CarPlay-Core)
- [Lysview](https://github.com/Lystic317/lysviewv2.0)
- [Repository SPAppstore](https://github.com/aaayd/SPAppstore-Repo)
- [Instrumente de împachetare SPAppstore](https://github.com/aaayd/SPAppstore)
- [OpenIHU](https://www.openihu.com/)

VBF-ul a fost împachetat folosind ZIP-ul original CarPlay Full 0.6.4-beta din arhiva de testare SPAppstore-Repo (snapshot `924e326bf547873b1c882d77c63cd1f21a97c955`; SHA-256 ZIP `0e7efb7ca77ec395d37f6c1f6299b9820a2854cd6abf8fd6410297ff466f06a8`). Executabilul nu a fost modificat și nici recompilat. Revizia exactă a codului sursă original care corespunde binarului nu a putut fi confirmată independent.

Aplicația este însoțită de [licența GPL-2.0](LICENSE-CarPlay-Full.txt) și de [notificările originale de copyright](NOTICE-CarPlay-Full.txt). Toate licențele și notificările componentelor incluse au fost păstrate. Consultă proiectele originale pentru codul sursă și termenii fiecărei componente. Acest repository este independent, neafiliat și neaprobat de Volvo sau Apple.

## Teste și feedback

Dacă ai testat chiar acest VBF, deschide un issue cu modelul și anul Volvo, versiunea IHU, comportamentul CarPlay original, rezultatul instalării și eventualele probleme. Nu publica VIN-ul sau alte date personale. Pachetul nu beneficiază de garanție sau de suport garantat.
