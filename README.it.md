# MN2-alt-launcher: una nuova Home per Renault MediaNav

*[English](README.md)*

`homeprova` è una schermata Home alternativa, con avvio delle app, per **Renault MediaNav Evolution, software 9.1.3** (Windows CE 6, MIPS). Parte da una chiavetta USB e scrive solo su quella.

Altre versioni e altri modelli di MediaNav non sono stati provati. Le pagine ridisegnate e quasi tutti i collegamenti dipendono da questa versione precisa.

![Home](docs/img/home.png)

> **Sperimentale.** Sviluppata su una sola auto, una Renault Clio IV. Usala solo da fermo e a tuo rischio. Non è un prodotto Renault, né è approvata da Renault.

## Cosa fa

- **Nuova Home** con Mappa, Audio, Telefono, Auto, orologio e le tue app.
- **Tasto "+"** per aggiungere e avviare qualsiasi `.exe` presente nell'unità o sulla chiavetta.
- **Pagine ridisegnate.** Radio, Media, Telefono, Auto e Impostazioni Renault hanno una grafica nuova e originale. Sotto continua a lavorare il programma di fabbrica.
- **Tasto Home** che resta sopra le altre app, nell'angolo che preferisci.
- **Colore a scelta**: 11 tinte pronte o una su misura. Tema giorno e notte.
- **Desktop di Windows CE** dalle impostazioni.
- **Retrocamera**: finché è sullo schermo, tutto ciò che è nostro sparisce.

| Radio | Media |
|---|---|
| ![Radio](docs/img/radio.png) | ![Media](docs/img/media.png) |
| **Telefono** | **Colori** |
| ![Telefono](docs/img/phone.png) | ![Colori](docs/img/colours.png) |

Le schermate vengono da un emulatore e mostrano dati inventati.

## A che punto è

| Funzione | Stato |
|---|---|
| Avvio dalla chiavetta, Home, tasto Home sopra le app | Visti funzionare in auto |
| Pagine ridisegnate (versione 7) | Provate in auto, prima impressione buona, non tutte le pagine controllate |
| Colori e tasto Home che resiste alle app che si riavviano da sole (versione 8) | Solo emulatore |
| Desktop di Windows CE (versione 9) | Solo emulatore |

Restano fuori dalla nuova grafica: mappa, retrocamera, tastiera a schermo, copertine, barre di avanzamento e disegni Eco. Per vederli usa il pulsante **"Vista Renault"**, che mostra la pagina di fabbrica.

## Compilare

Servono un computer Linux o Mac con un normale clang che supporti MIPS, e Python 3. Nessun SDK Microsoft.

```bash
sudo apt install clang python3      # Debian / Ubuntu
brew install llvm                   # macOS
```

```bash
git clone https://github.com/Alex2610/MN2-alt-launcher
cd MN2-alt-launcher
./build.sh homeprova
```

Il risultato è `build/homeprova.exe`.

## Installare sulla chiavetta

1. Copia `build/homeprova.exe` nella **cartella principale** di una chiavetta FAT32 e chiama la copia **`ULC2_recovery.exe`**. Il programma di avvio di fabbrica esegue un file con quel nome quando inserisci una chiavetta. Se ne hai già uno, tienine una copia.
2. Parcheggia, accendi l'unità e inserisci la chiavetta.
3. Compare un tasto Home grigio. Quando prende il colore scelto, circa 20 secondi dopo l'avvio dell'interfaccia di fabbrica, toccalo.

**Per toglierla**, estrai la chiavetta, cancella il file e riavvia l'unità. Nell'unità non viene installato niente.

## Primo controllo

Da fermo, con il piede sul freno:

1. Inserisci la retromarcia e controlla che l'immagine della telecamera sia completamente libera.
2. Apri Mappa, Audio, Telefono e Auto, tornando ogni volta con il tasto Home.
3. Fatti chiamare mentre è aperta la Home.

Se qualcosa non va, togli la chiavetta e riavvia.

## Impostazioni

| Gruppo | Cosa contiene |
|---|---|
| Schermo | Tema, angolo del tasto Home, Impostazioni Renault, grafica nuova o di fabbrica, colore |
| App | Gestione delle app, desktop di Windows CE, desktop nella Home, nuova app |
| Collegamenti | Collega Mappa, Audio, Telefono, Auto e Android Auto a un programma o a una finestra |
| Avanzate | Informazioni, rapporto, chiusura se inattiva, azzeramento dei collegamenti, uscita |

Le impostazioni sono in `homeprova.cfg`, sulla chiavetta. `homeprova_diario.txt` è il diario dell'ultimo avvio. **Rileggi diario e rapporto prima di condividerli:** elencano programmi e finestre della tua unità.

## Sicurezza

- Non scrive mai nella memoria, nel firmware o nel registro dell'unità e non sostituisce i file di fabbrica.
- Rifiuta di avviare programmi il cui nome fa pensare ad aggiornamenti, flash, formattazioni o ripristini.
- Legge la memoria del programma di fabbrica `AppMain.exe`, ma non la modifica. Gli indirizzi valgono solo per la 9.1.3 e vengono usati solo se il file ha la dimensione prevista.
- I programmi che avvii tu e il desktop di Windows CE non hanno questi limiti. Non cancellare né spostare nulla in `\Windows` o `\Storage Card`.

Come funziona: [docs/COME_FUNZIONA.md](docs/COME_FUNZIONA.md).

## Contribuire

Le segnalazioni sono benvenute, soprattutto con la versione software dell'unità e il diario. Per favore **non caricare** programmi, firmware o immagini Renault. I pulsanti "Altro" sono quelli che il programma non riconosce: nel diario c'è il numero della loro immagine.

## ☕ Sostieni il progetto

Se questo progetto ti è utile, puoi [offrirmi un caffè su Ko-fi](https://ko-fi.com/alex2610).

Questo progetto usa gli strumenti di [cluth17](https://github.com/cluth17), autore di [window-ce-mips-carplay-starter](https://github.com/cluth17/window-ce-mips-carplay-starter). Non abbiamo trovato un suo link pubblico per donazioni, ma puoi sostenere il suo lavoro con una stella o un contributo. Se conosci un link, apri una segnalazione e lo aggiungeremo qui.

## Crediti e licenza

MIT, vedi [LICENSE](LICENSE). Sistema di compilazione, linker e intestazioni per Windows CE vengono da [cluth17/window-ce-mips-carplay-starter](https://github.com/cluth17/window-ce-mips-carplay-starter) (MIT). Icone e disposizione sono originali. Non sono inclusi codice, immagini o firmware Renault. Renault e MediaNav sono marchi dei rispettivi proprietari.
