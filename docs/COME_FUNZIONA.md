# Come funziona

*[English](HOW_IT_WORKS.md)*

Ricavato studiando una sola unità con software 9.1.3, per far convivere questo programma con quello di fabbrica.

**Avvio.** Quando compare un volume di nome `MD` (la chiavetta USB), il programma di avvio di fabbrica esegue `\MD\ULC2_recovery.exe`, se c'è. Con quel nome homeprova parte in modo automatico: mostra solo il tasto Home e aspetta l'interfaccia di fabbrica.

**Un solo programma di fabbrica.** Radio, media, telefono e impostazioni non sono app separate, ma pagine dentro `AppMain.exe`. Ogni pagina è un oggetto con l'elenco dei suoi comandi: posizione, testo, stato e codice.

**Ridisegnare una pagina.** Circa tre volte al secondo homeprova legge quell'elenco con `ReadProcessMemory` e dispone testi e pulsanti a modo suo. Un tocco invia alla pagina di fabbrica la pressione e il rilascio, al centro del pulsante corrispondente. I pulsanti senza testo prendono il nome dal numero della loro immagine.

**Aprire una sezione.** Torna alla Home di fabbrica e lì preme il pulsante vero. Se la memoria non si legge, ripiega sui messaggi tra finestre.

**Mappa.** Il navigatore disegna su un livello separato, quindi la mappa si vede sempre nella sua forma originale.

**Retrocamera.** 25 volte al secondo controlla se la finestra `RVC WND` è visibile. Se lo è, nasconde tutte le proprie finestre.

**Tasto Home.** Cinque volte al secondo controlla che il tasto sia davvero la finestra più in alto nel suo angolo e, se non lo è, lo riporta su. Se un programma avviato si chiude dopo aver lanciato una copia di sé, segue la copia.

**Funzioni mancanti.** Le funzioni di Windows CE senza numero noto vengono cercate per nome all'avvio. Se ne manca una, si rinuncia solo a quella parte.
