/* homeprova: Home di prova per MediaNav (Windows CE 6, MIPS). Programma normale, parte dalla chiavetta.
 * Scrive solo nella propria cartella: homeprova.cfg (app scelte, tema) e homeprova_rapporto.txt (solo se richiesto).
 * Le funzioni senza numero in ordinals/ vengono cercate per nome all'avvio: se mancano, il programma ne fa a meno. */
#include "wince.h"
#include "icone.h"

#define MAXAPP 9
#define MAXFILE 200
#define NOMELEN 100
#define NESSUNO 0xFFFFFFFFu
#define FERMO_MS 600000u            /* si chiude da sola dopo 10 minuti senza tocchi */

typedef struct { u16 anno, mese, giornoset, giorno, ora, minuto, secondo, ms; } ORA;
typedef BOOL (*ENUMFN)(HWND, i32);
static void (*pGetLocalTime)(ORA *);
static BOOL (*pEnumWindows)(ENUMFN, i32);
static DWORD (*pGetWindowThreadProcessId)(HWND, DWORD *);
static BOOL (*pIsWindowVisible)(HWND);
static HWND (*pFindWindowW)(const WCHAR *, const WCHAR *);
static BOOL (*pPostMessageW)(HWND, u32, u32, i32);
static HWND (*pWindowFromPoint)(i32, i32);     /* il punto e' passato per valore: due registri */
static BOOL (*pSetWindowPos)(HWND, HWND, i32, i32, i32, i32, u32);
static u32 (*pRegisterWindowMessageW)(const WCHAR *);
static HANDLE (*pOpenProcess)(DWORD, BOOL, DWORD);
static BOOL (*pReadProcessMemory)(HANDLE, const void *, void *, DWORD, DWORD *);
static i32 (*pRegQueryValueExW)(HKEY, const WCHAR *, DWORD *, DWORD *, u8 *, DWORD *);
static i32 (*pGetWindowTextW)(HWND, WCHAR *, i32);
static i32 (*pGetClassNameW)(HWND, WCHAR *, i32);
static HANDLE (*pSnapshot)(DWORD, DWORD);
static BOOL (*pFirst)(HANDLE, PROCESSENTRY32 *);
static BOOL (*pNext)(HANDLE, PROCESSENTRY32 *);
static BOOL (*pCloseSnapshot)(HANDLE);

enum { V_HOME, V_APP, V_SFOGLIA, V_CONFERMA, V_INFO, V_MSG, V_IMP, V_COLLEGA, V_AUDIO, V_PAGINA, V_COLORE, V_MISURA };
enum { A_NO, A_HOME, A_APP, A_TEMA, A_INFO, A_IMP, A_IMPREN, A_GRUPPO, A_LATO, A_CHIUSURA, A_AZZERA, A_GESTISCI, A_SEZIONE, A_COLLEGA, A_FINESTRA, A_PROGRAMMA, A_SCOLLEGA, A_PAGFIN, A_TASTO, A_ESCI, A_AVVIA, A_AGGIUNGI, A_MODIFICA, A_SU, A_PAGINA, A_FILE, A_CONFERMA, A_RAPPORTO, A_CTL, A_GRAFICA, A_COLORE, A_TINTA, A_MISURA, A_PIUMENO, A_DESKTOP, A_DESKHOME };

typedef struct {
    RECT r; u32 bg, fg, fg2; WCHAR a[MAX_PATH], b[MAX_PATH]; int sa, sb, centro, act, arg; const Icona *ico;
} VOCE;
static VOCE voci[80];
static int nvoci, giu = -1;

static HWND wnd, tasto;
static int W, H, vista, dopoMsg, modifica, giorno, fuori, tocchi, minutoVisto = -1;
static u32 ultimoTocco;
static WCHAR cartella[MAX_PATH], mioNome[MAX_PATH], app[MAXAPP][MAX_PATH], msg1[MAX_PATH], msg2[MAX_PATH];
static int napp;
/* le sezioni: ognuna si collega a un programma ("\\percorso.exe") o a una finestra aperta ("=exe TAB classe TAB titolo") */
enum { S_MAPPA, S_AUDIO, S_TEL, S_AUTO, S_AA, NSEZ };
static const WCHAR *const nomeSez[NSEZ] = { L"Mappa", L"Audio", L"Telefono", L"Auto", L"Android Auto" };
static WCHAR legame[NSEZ][MAX_PATH];
static const WCHAR *const nomeAngolo[4] = { L"Basso a sinistra", L"Basso a destra", L"Alto a destra", L"Alto a sinistra" };
static int vecchia;                 /* 1 = pagine con la grafica Renault */
static u32 attesa; static WCHAR nomePag[40];
static int inDesktop;               /* desktop di Windows CE aperto: il tasto Home sta in alto a destra, lontano da Start */
static int gruppo, angolo, mai, sezione = -1;          /* sezione: quella da collegare, -1 = si aggiunge un'app */
typedef struct { HWND h; WCHAR exe[64], classe[64], tit[64]; } FIN;
static FIN fin[24];
static int nfin, pagFin;
static WCHAR dir[MAX_PATH], scelto[MAX_PATH], nomi[MAXFILE][NOMELEN];
static u8 eDir[MAXFILE];
static int nfile, pagina;
static WCHAR nomeProc[MAX_PATH]; static u32 chiusa;      /* chiusa: da quando il programma avviato non c'e' piu' */
static HANDLE processo;             /* l'app avviata da noi, se ancora aperta */

/* ---- colori ---- */
#define NERO RGB(10, 12, 11)
/* il colore in evidenza, a scelta; SOPRA e' il testo che ci si legge meglio */
static u32 evidenza = RGB(255, 166, 43); static int daSalvare;
#define AMBRA evidenza
#define SOPRA sopra(evidenza)
static u32 sopra(u32 c) { return (c & 255) * 3 + (c >> 8 & 255) * 6 + (c >> 16 & 255) >= 1100 ? NERO : RGB(255, 255, 255); }
static const struct { const WCHAR *nome; u32 c; } tinte[11] = {
    { L"Arancione", RGB(255, 166, 43) }, { L"Celeste", RGB(92, 200, 255) }, { L"Blu", RGB(47, 111, 237) }, { L"Turchese", RGB(45, 212, 191) },
    { L"Verde", RGB(88, 204, 92) }, { L"Lime", RGB(190, 227, 60) }, { L"Giallo", RGB(255, 214, 51) }, { L"Rosso", RGB(214, 48, 49) },
    { L"Rosa", RGB(255, 128, 171) }, { L"Viola", RGB(150, 97, 240) }, { L"Argento", RGB(160, 172, 180) } };
static const WCHAR *nomeTinta(void) { int i; for (i = 0; i < 11; i++) if (tinte[i].c == evidenza) return tinte[i].nome; return L"Su misura"; }
static u32 cFondo(void) { return giorno ? RGB(233, 236, 232) : NERO; }
static u32 cScheda(void) { return giorno ? RGB(255, 255, 255) : RGB(26, 30, 28); }
static u32 cTasto(void) { return giorno ? RGB(205, 212, 207) : RGB(50, 57, 54); }
static u32 cBarra(void) { return giorno ? RGB(211, 217, 212) : RGB(26, 30, 28); }
static u32 cTesto(void) { return giorno ? RGB(16, 20, 18) : RGB(244, 246, 242); }
static u32 cGrigio(void) { return giorno ? RGB(54, 64, 58) : RGB(195, 203, 197); }

/* ---- testo ---- */
static int lung(const WCHAR *s) { int n = 0; while (s[n]) n++; return n; }
static void copia(WCHAR *d, const WCHAR *s, int max) { int i = 0; while (s[i] && i < max - 1) { d[i] = s[i]; i++; } d[i] = 0; }
static void unisci(WCHAR *d, const WCHAR *s, int max) { int n = lung(d); if (n < max - 1) copia(d + n, s, max - n); }
static void numero(WCHAR *d, u32 v, int cifre, int max) {
    WCHAR t[12]; int i = 11; t[i] = 0;
    do { t[--i] = (WCHAR)(L'0' + v % 10); v /= 10; cifre--; } while ((v || cifre > 0) && i > 0);
    unisci(d, t + i, max);
}
static WCHAR minusc(WCHAR c) { return c >= L'A' && c <= L'Z' ? (WCHAR)(c + 32) : c; }
static int uguali(const WCHAR *a, const WCHAR *b) { while (*a && minusc(*a) == minusc(*b)) { a++; b++; } return minusc(*a) == minusc(*b); }
static int inizia(const WCHAR *s, const WCHAR *p) { while (*p) if (minusc(*s++) != minusc(*p++)) return 0; return 1; }
static int contiene(const WCHAR *s, const WCHAR *p) { for (; *s; s++) if (inizia(s, p)) return 1; return 0; }
static const WCHAR *file(const WCHAR *p) { const WCHAR *u = p; for (; *p; p++) if (*p == L'\\') u = p + 1; return u; }
static int eExe(const WCHAR *s) { int n = lung(s); return n > 4 && uguali(s + n - 4, L".exe"); }
static void titolo(WCHAR *d, const WCHAR *p) {
    const WCHAR *f = file(p); int n;
    if (uguali(f, L"nngnavi.exe")) { copia(d, L"Navigatore", 60); return; }
    if (uguali(f, L"explorer.exe")) { copia(d, L"Desktop CE", 60); return; }
    if (uguali(f, L"usbdiag.exe")) { copia(d, L"Diagnosi USB", 60); return; }
    copia(d, f, 60); n = lung(d); if (n > 4 && eExe(d)) d[n - 4] = 0;
}
/* aggiornamenti, scritture della memoria e simili: mai, nemmeno se scritti a mano nel file .cfg */
static int vietato(const WCHAR *p) {
    static const WCHAR *const no[] = { L"update", L"upgrade", L"install", L"flash", L"format", L"micom", L"boot", L"erase", L"reset" };
    const WCHAR *f = file(p); u32 i;
    for (i = 0; i < sizeof no / sizeof no[0]; i++) if (contiene(f, no[i])) return 1;
    return 0;
}

/* ---- file di configurazione, UTF-16 ---- */
static void percorso(WCHAR *d, const WCHAR *nome) { copia(d, cartella, MAX_PATH); unisci(d, nome, MAX_PATH); }
static int scriviRiga(HANDLE f, const WCHAR *s) {
    DWORD n, l = (DWORD)lung(s) * 2;
    return (!l || (WriteFile(f, s, l, &n, NULL) && n == l)) && WriteFile(f, L"\r\n", 4, &n, NULL) && n == 4;
}
static HANDLE nuovoFile(const WCHAR *nome) {
    WCHAR p[MAX_PATH]; HANDLE f; DWORD n; percorso(p, nome);
    f = CreateFileW(p, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f != INVALID_HANDLE_VALUE) WriteFile(f, L"\xFEFF", 2, &n, NULL);
    return f;
}
static int salva(void) {
    HANDLE f = nuovoFile(L"homeprova.cfg"); int i, ok;
    if (f == INVALID_HANDLE_VALUE) return 0;
    ok = scriviRiga(f, giorno ? L"tema=giorno" : L"tema=notte");
    if (evidenza != tinte[0].c) {
        static WCHAR l[16]; int k; copia(l, L"colore=000000", 16);
        for (k = 0; k < 6; k++) l[7 + k] = L"0123456789ABCDEF"[evidenza >> (k / 2 * 8 + (k & 1 ? 0 : 4)) & 15];     /* RRGGBB */
        ok &= scriviRiga(f, l);
    }
    if (vecchia) ok &= scriviRiga(f, L"grafica=renault");
    if (angolo) { static WCHAR l[10]; copia(l, L"angolo=0", 10); l[7] = (WCHAR)(L'0' + angolo); ok &= scriviRiga(f, l); }
    if (mai) ok &= scriviRiga(f, L"chiusura=mai");
    for (i = 0; i < NSEZ; i++) if (legame[i][0]) {
        static WCHAR l[MAX_PATH + 8]; copia(l, L"lega0", 8); l[4] = (WCHAR)(L'0' + i); unisci(l, legame[i], MAX_PATH + 8); ok &= scriviRiga(f, l);
    }
    for (i = 0; i < napp; i++) ok &= scriviRiga(f, app[i]);
    FlushFileBuffers(f); CloseHandle(f);
    return ok;
}
static void carica(void) {
    static WCHAR t[9000]; WCHAR p[MAX_PATH]; HANDLE f; DWORD n = 0; int i, j;
    percorso(p, L"homeprova.cfg");
    f = CreateFileW(p, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) return;
    if (!ReadFile(f, t, sizeof t - 2, &n, NULL)) n = 0;
    CloseHandle(f); t[n / 2] = 0;
    for (i = t[0] == 0xFEFF; t[i];) {
        for (j = 0; t[i] && t[i] != L'\r' && t[i] != L'\n'; i++) if (j < MAX_PATH - 1) p[j++] = t[i];
        p[j] = 0;
        while (t[i] == L'\r' || t[i] == L'\n') i++;
        if (uguali(p, L"tema=giorno")) giorno = 1;
        else if (uguali(p, L"grafica=renault")) vecchia = 1;
        else if (inizia(p, L"angolo=") && p[7] >= L'0' && p[7] < L'4') angolo = p[7] - L'0';
        else if (inizia(p, L"tasto=")) continue;
        else if (inizia(p, L"colore=") && lung(p) == 13) {
            u32 c = 0; int k, v = 0;
            for (k = 0; k < 6 && v >= 0; k++) { WCHAR q = minusc(p[7 + k]); v = q >= L'0' && q <= L'9' ? q - L'0' : q >= L'a' && q <= L'f' ? q - L'a' + 10 : -1; if (v >= 0) c |= (u32)v << (k / 2 * 8 + (k & 1 ? 0 : 4)); }
            if (v >= 0) evidenza = c;
        }
        else if (uguali(p, L"chiusura=mai")) mai = 1;
        else if (inizia(p, L"lega") && p[4] >= L'0' && p[4] < L'0' + NSEZ && (p[5] == L'=' || (p[5] == L'\\' && eExe(p) && !vietato(p)))) copia(legame[p[4] - L'0'], p + 5, MAX_PATH);
        else if (p[0] == L'\\' && eExe(p) && !vietato(p) && napp < MAXAPP) copia(app[napp++], p, MAX_PATH);
    }
}

static void messaggio(const WCHAR *a, const WCHAR *b, int dopo) { copia(msg1, a, MAX_PATH); copia(msg2, b, MAX_PATH); dopoMsg = dopo; vista = V_MSG; }

/* ---- processi e finestre ---- */
static DWORD cercaPid(const WCHAR *nome) {
    static PROCESSENTRY32 e; HANDLE s; DWORD pid = 0; BOOL ok;
    if (!pSnapshot || !pFirst || !pNext || !pCloseSnapshot) return 0;
    s = pSnapshot(TH32CS_SNAPPROCESS, 0);
    if (s == INVALID_HANDLE_VALUE || !s) return 0;
    memset(&e, 0, sizeof e); e.dwSize = sizeof e;
    for (ok = pFirst(s, &e); ok; e.dwSize = sizeof e, ok = pNext(s, &e)) if (uguali(file(e.szExeFile), nome)) { pid = e.th32ProcessID; break; }
    pCloseSnapshot(s);
    return pid;
}
static HWND trovata;
static BOOL cercaFinestra(HWND h, i32 pid) {
    DWORD p = 0; pGetWindowThreadProcessId(h, &p);
    if (p == (DWORD)pid && pIsWindowVisible(h)) { trovata = h; return FALSE; }
    return TRUE;
}
static void diario(const WCHAR *testo, const WCHAR *altro);
static int camera, automatico;      /* camera: la retrocamera è sullo schermo; automatico: avviati dalla chiavetta */
/* MicomManager mostra la retrocamera nella finestra "RVC WND": finché è visibile noi spariamo del tutto */
static int retromarcia(void) { HWND h = pFindWindowW ? pFindWindowW(L"RVC WND", NULL) : NULL; return h && pIsWindowVisible && pIsWindowVisible(h); }
/* l'interfaccia Renault è un programma solo, AppMain.exe */
static int renault(void) { return (pFindWindowW && pFindWindowW(L"AppMain", NULL)) || cercaPid(L"AppMain.exe"); }
static void lasciaSchermo(void) { fuori = 1; if (camera) return; ShowWindow(tasto, 4 /* senza attivarlo */); ShowWindow(wnd, SW_HIDE); }
static void inCima(void);
static int creaTasto(void);
static int ang(void) { return inDesktop ? 2 : angolo; }
#define ESPLORA L"\\Windows\\explorer.exe"
static DWORD pidDi(HWND h) { DWORD p = 0; if (h && pGetWindowThreadProcessId) pGetWindowThreadProcessId(h, &p); return p; }
/* la finestra di un altro programma che ci copre; 0 = nessuna, oppure Renault, navigatore o retrocamera */
static HWND estranea(void) {
    HWND h = pWindowFromPoint ? pWindowFromPoint(W / 2, H / 2) : NULL; DWORD p = pidDi(h);
    if (!p || h == wnd || h == tasto || retromarcia() || p == pidDi(wnd)) return NULL;
    if (pFindWindowW && (p == pidDi(pFindWindowW(L"AppMain", NULL)) || p == pidDi(pFindWindowW(L"NAVI", NULL)))) return NULL;
    return h;
}
static void torna(void) {
    HWND h;
    fuori = 0; ultimoTocco = GetTickCount();
    if (camera) return;
    if (inDesktop) {                                            /* la barra di Windows non deve coprire la Home */
        inDesktop = 0; creaTasto(); h = pFindWindowW ? pFindWindowW(L"HHTaskBar", NULL) : NULL;
        if (h && pSetWindowPos) pSetWindowPos(h, (HWND)-2, 0, 0, 0, 0, 0x13);
    }
    /* un'app "sempre in primo piano" (Android Auto) coprirebbe la Home: le si toglie solo quella precedenza, resta aperta */
    h = estranea(); if (h && pSetWindowPos) pSetWindowPos(h, (HWND)-2, 0, 0, 0, 0, 0x13);
    ShowWindow(tasto, SW_HIDE); ShowWindow(wnd, SW_SHOW); SetForegroundWindow(wnd); InvalidateRect(wnd, NULL, FALSE);
}
/* cinque volte al secondo: il tasto Home deve esserci ogni volta che sullo schermo non c'e' la nostra Home */
static void sorveglia(void) {
    static int coperta; HWND h;
    if (camera || retromarcia()) { coperta = 0; return; }       /* con la retrocamera, mai niente sopra */
    if (fuori) {
        coperta = 0;
        if (pWindowFromPoint && pWindowFromPoint(ang() == 1 || ang() == 2 ? W - 36 : 36, ang() < 2 ? H - 28 : 28) != tasto) { ShowWindow(tasto, 4); inCima(); InvalidateRect(tasto, NULL, FALSE); }
        return;
    }
    h = pWindowFromPoint ? pWindowFromPoint(W / 2, H / 2) : NULL;
    if (!h || h == wnd || h == tasto) { coperta = 0; return; }
    if (++coperta < 3) return;                                  /* coperti da oltre mezzo secondo */
    coperta = 0; diario(L"Home coperta da un'altra finestra: rimetto il tasto", L""); vista = V_HOME; lasciaSchermo(); inCima();
}
static void desktop(void);
static void avvia(const WCHAR *p) {
    PROCESS_INFORMATION pi; DWORD pid; WCHAR t[80];
    if (vietato(p)) { messaggio(L"App bloccata", L"Il nome sembra quello di un aggiornamento o di un ripristino.", vista); return; }
    if (GetFileAttributesW(p) == 0xFFFFFFFFu) { messaggio(L"File non trovato", p, vista); return; }
    if (uguali(p, ESPLORA)) { desktop(); return; }
    pid = cercaPid(file(p));
    if (pid) {                                                  /* già aperta: mai una seconda copia */
        trovata = NULL;
        if (pEnumWindows && pGetWindowThreadProcessId && pIsWindowVisible) pEnumWindows(cercaFinestra, (i32)pid);
        if (!trovata) { messaggio(L"È già attiva", L"Il programma gira, ma non ha una finestra visibile da mostrare.", vista); return; }
        lasciaSchermo(); SetForegroundWindow(trovata);
        return;
    }
    memset(&pi, 0, sizeof pi);
    if (!CreateProcessW(p, NULL, NULL, NULL, FALSE, 0, NULL, NULL, NULL, &pi)) {
        copia(t, L"Windows CE ha risposto con l'errore ", 80); numero(t, GetLastError(), 1, 80);
        messaggio(L"L'app non parte", t, vista); return;
    }
    CloseHandle(pi.hThread);
    if (processo) CloseHandle(processo);
    processo = pi.hProcess; chiusa = 0; copia(nomeProc, file(p), MAX_PATH);
    lasciaSchermo();
}
/* elenco delle finestre visibili degli altri programmi */
static BOOL raccogli(HWND h, i32 u) {
    FIN *f = &fin[nfin]; DWORD p = 0; (void)u;
    if (nfin >= 24) return FALSE;
    if (h == wnd || h == tasto || !pIsWindowVisible(h)) return TRUE;
    f->h = h; f->exe[0] = f->classe[0] = f->tit[0] = 0;
    pGetClassNameW(h, f->classe, 63); pGetWindowTextW(h, f->tit, 63); pGetWindowThreadProcessId(h, &p);
    numero(f->exe, p, 1, 64);                                   /* prima il numero, poi il nome: vedi sotto */
    nfin++; return TRUE;
}
static void leggiFinestre(void) {
    static PROCESSENTRY32 e; HANDLE s; BOOL ok; int i; WCHAR n[16];
    nfin = pagFin = 0;
    if (!pEnumWindows || !pIsWindowVisible || !pGetClassNameW || !pGetWindowTextW || !pGetWindowThreadProcessId) return;
    pEnumWindows(raccogli, 0);
    if (!pSnapshot || !pFirst || !pNext || !pCloseSnapshot) return;
    s = pSnapshot(TH32CS_SNAPPROCESS, 0); if (s == INVALID_HANDLE_VALUE || !s) return;
    memset(&e, 0, sizeof e); e.dwSize = sizeof e;
    for (ok = pFirst(s, &e); ok; e.dwSize = sizeof e, ok = pNext(s, &e)) {
        n[0] = 0; numero(n, e.th32ProcessID, 1, 16);
        for (i = 0; i < nfin; i++) if (uguali(fin[i].exe, n)) copia(fin[i].exe, file(e.szExeFile), 64);
    }
    pCloseSnapshot(s);
}
static void legaFinestra(WCHAR *d, const FIN *f) {
    copia(d, L"=", MAX_PATH); unisci(d, f->exe, MAX_PATH); unisci(d, L"\t", MAX_PATH); unisci(d, f->classe, MAX_PATH);
    unisci(d, L"\t", MAX_PATH); unisci(d, f->tit, MAX_PATH);
}
/* ---- comandi a Renault, letti in AppMain.exe 9.1.3 ----
 * Tasto fisico: messaggio 0x8064 alla finestra AppMain, mittente 3 (MicomManager), comando 0x75, 4 byte = numero del tasto. Da molte
 *   pagine Radio e Media cambiano solo la sorgente, senza mostrarla.
 * Pagina della sorgente attiva: messaggio registrato "NAVItoSYSTEM" alla finestra MgrSys, 3011: quello che manda il navigatore
 *   quando si tocca il suo pulsante Media.
 * Mappa: messaggio registrato "SYSTEMtoNAVI" alla finestra NAVI, 2005. La mappa sta su un livello video a parte, che AppMain
 *   accende quando il navigatore risponde 3003. */
enum { T_TELEFONO = 0, T_SORGENTE = 3, T_RADIO = 8, T_MEDIA = 9 };
enum { D_NIENTE, D_PAGINA, D_MAPPA, D_VAI, D_ESITO, D_DESKTOP };
static int dopoCosa; static u32 dopoQuando;
static WCHAR ultimo[400];
static HWND trova(const WCHAR *c) { return pFindWindowW ? pFindWindowW(c, NULL) : NULL; }
static int stessaVersione(void) {
    static FINDDATA d; HANDLE h = FindFirstFileW(L"\\Storage Card\\System\\AppMain.exe", &d);
    if (h == INVALID_HANDLE_VALUE) return 0;
    FindClose(h); return d.nFileSizeLow == 1782272;
}
/* sorgente attiva secondo AppMain: 1-3 radio, da 4 in su media, 8 e 10 telefono; -1 se non si riesce a leggerla. Sola lettura. */
static int sorgente(void) {
    DWORD pid = cercaPid(L"AppMain.exe"), n = 0; u32 sys = 0, v = 0; HANDLE p; int ok;
    if (!pid || !pOpenProcess || !pReadProcessMemory || !stessaVersione()) return -1;
    p = pOpenProcess(0, FALSE, pid); if (!p) return -1;
    ok = pReadProcessMemory(p, (void *)0x1902dc, &sys, 4, &n) && n == 4 && sys > 0x10000 && !(sys & 3)
      && pReadProcessMemory(p, (void *)(sys + 0xc0 + 0x16fc), &v, 4, &n) && n == 4 && v < 32;
    CloseHandle(p);
    return ok ? (int)v : -1;
}
static int mappaAccesa(void) {
    HKEY k; DWORD v = 0, n = 4, t = 0; int ok;
    if (!pRegQueryValueExW || RegOpenKeyExW(HKLM, L"LGE\\SystemInfo", 0, KEY_READ, &k)) return -1;
    ok = !pRegQueryValueExW(k, L"OGL_ENABLE", NULL, &t, (u8 *)&v, &n); RegCloseKey(k);
    return ok ? v != 0 : -1;
}
static void nota(const WCHAR *t) { unisci(ultimo, t, 400); }
static void notaN(const WCHAR *t, int v) { nota(t); if (v < 0) nota(L"?"); else numero(ultimo, (u32)v, 1, 400); }
static int aMgrSys(u32 cmd, i32 lp) {
    HWND h = trova(L"MgrSys"); u32 m = pRegisterWindowMessageW ? pRegisterWindowMessageW(L"NAVItoSYSTEM") : 0;
    notaN(L"; MgrSys ", (int)cmd); if (!h || !m || !pPostMessageW) { nota(L" NO"); return 0; }
    return pPostMessageW(h, m, cmd, lp);
}
static void tastoFisico(int t) {
    HWND h = trova(L"AppMain");
    notaN(L"; tasto ", t); if (!h || !pPostMessageW) { nota(L" NO"); return; }
    pPostMessageW(h, 0x8064, 0x75u << 16 | 3u << 8 | 4u, t);
}
/* ---- pulsanti veri di AppMain 9.1.3, letti dalla sua memoria (mai scritta) ----
 * 0x18be40: elenco delle pagine aperte e loro numero; l'ultima e' quella in vista. Pagina: +0 tabella delle funzioni (+0x44 gestore
 * dei pulsanti), +8 elenco dei comandi e loro numero, +0x50 finestra, +0x78 avviso aperto. Pulsante: +8 x, y, larghezza, altezza,
 * +0x30 stato (0x100 = attivo; i 6 bit bassi il tipo, 3 o 5 = si preme), +0x4c codice. */
#define G_HOME 0x23624u
enum { P_RADIO = 0x3e8, P_MEDIA = 0x3e9, P_TEL = 0x3ea, P_MAPPA = 0x3eb, P_NAV = 0x3ec, P_IMP = 0x3ed, P_ECO = 0x3ee, P_4X4 = 0x3ef, P_VEICOLO = 0x3f0 };
static const struct { u32 gestore; u16 casa; } tornaHome[] = {      /* codice del pulsante Home in ogni pagina */
    {0x29310,0x3eb},{0x2a698,0x3ee},{0x2ce2c,0x3f2},{0x31340,0x3e9},{0x34b08,0x3e9},{0x38b9c,0x3ef},{0x3b284,0x3ec},{0x3cb6c,0x3ee},{0x3e818,0x3ef},{0x41dd4,0x3ed},
    {0x43bbc,0x3ee},{0x48628,0x3ef},{0x4aff0,0x3ed},{0x4d740,0x3ef},{0x4f828,0x3ef},{0x540a4,0x3ef},{0x5cddc,0x3f7},{0x85990,0x3ef},{0x874c4,0x3ed},{0x88a14,0x3ea},
    {0x8a918,0x3e9},{0x90ca4,0x3ef},{0x92b04,0x3ee},{0x94f24,0x3ef},{0x9712c,0x3e9},{0x99dfc,0x3ef},{0x9bebc,0x3ed},{0x9fb24,0x3f6},{0xa24a0,0x3e9} };
static HANDLE memP;
static int leggi(u32 da, void *a, u32 n) { DWORD g = 0; return da >= 0x10000 && !(da & 3) && pReadProcessMemory(memP, (void *)da, a, n, &g) && g == n; }
static struct { u32 dlg, gestore, hwnd, avviso, ctl, nctl; } pag;
static int leggiPagina(void) {
    static u32 presa; u32 v[2], t, f; DWORD pid;
    pag.avviso = 0;
    if (!memP || GetTickCount() - presa > 5000) {               /* il processo si ricerca ogni 5 secondi */
        if (memP) { CloseHandle(memP); memP = NULL; }
        pid = cercaPid(L"AppMain.exe"); presa = GetTickCount();
        if (!pid || !pOpenProcess || !pReadProcessMemory || !stessaVersione() || !(memP = pOpenProcess(0, FALSE, pid))) return 0;
    }
    return leggi(0x18be40, v, 8) && v[1] >= 1 && v[1] < 64 && leggi(v[0] + 4 * (v[1] - 1), &pag.dlg, 4) && leggi(pag.dlg, &t, 4) && leggi(t + 0x44, &f, 4)
        && f >= 0x11000 && f < 0x138000 && (pag.gestore = f) && leggi(pag.dlg + 0x50, &pag.hwnd, 4) && pag.hwnd && leggi(pag.dlg + 0x78, &pag.avviso, 4)
        && leggi(pag.dlg + 8, &pag.ctl, 8) && pag.nctl < 400;
}
/* preme il pulsante con quel codice, se c'e' ed e' attivo: due messaggi alla pagina, come un dito al centro */
static int premiCodice(u32 codice) {
    u32 i, c, b[5], st, cod; i32 lp;
    for (i = 0; i < pag.nctl; i++) {
        if (!leggi(pag.ctl + 4 * i, &c, 4) || !leggi(c + 0x30, &st, 4) || !(st & 0x100) || ((st & 0x3f) != 3 && (st & 0x3f) != 5)) continue;
        if (!leggi(c + 0x4c, &cod, 4) || cod != codice || !leggi(c + 8, b, 16) || b[0] > 799 || b[1] > 479 || !b[2] || !b[3] || b[2] > 800 || b[3] > 480) continue;
        lp = (i32)((b[1] + b[3] / 2) << 16 | (b[0] + b[2] / 2));
        notaN(L"; premo ", (int)codice);
        return pPostMessageW && pPostMessageW((HWND)pag.hwnd, WM_LBUTTONDOWN, 1, lp) && pPostMessageW((HWND)pag.hwnd, WM_LBUTTONUP, 0, lp);
    }
    return 0;
}
/* ---- la pagina di AppMain, letta e ricomposta con una disposizione nostra ----
 * Comando: +0 tabella (dice il tipo di pulsante), +8 rettangolo, +0x28 codice immagine, +0x30 stato (0x80 visibile, 0x100 attivo),
 * +0x38 scelto, +0x4c codice. Testo: +0x74 nelle etichette, +0xec nei pulsanti, +0x884 il secondo. */
typedef struct { i32 x, y, w, h, img; u32 cod; u8 tipo, attivo, scelto, usato; WCHAR t[64], u[64]; } CTL;
static CTL ct[96], letti[96];
static int nct; static u32 vistaHwnd, impronta;
static int leggiVista(void) {
    u32 d, t, f, l[2], c, b[4], st, w, i, k, somma = 2166136261u; CTL *q;
    if (!leggiPagina()) return 0;
    d = pag.dlg; vistaHwnd = pag.hwnd; l[0] = pag.ctl; l[1] = pag.nctl;
    if (pag.avviso) {                                           /* un avviso ha comandi e finestra suoi */
        d = pag.avviso;
        if (!leggi(d, &t, 4) || !leggi(t + 0x44, &f, 4) || f < 0x11000 || f >= 0x138000 || !leggi(d + 8, l, 8) || l[1] >= 400) return 0;
        if (leggi(d + 0x50, &w, 4) && w) vistaHwnd = w;
    }
    memset(ct, 0, sizeof ct); nct = 0;
    for (i = 0; i < l[1] && nct < 96; i++) {
        q = &ct[nct];
        if (!leggi(l[0] + 4 * i, &c, 4) || !leggi(c, &t, 4) || !leggi(c + 0x30, &st, 4) || !(st & 0x80) || !leggi(c + 8, b, 16)) continue;
        if ((i32)b[0] < -50 || (i32)b[0] > 799 || (i32)b[1] < -50 || (i32)b[1] > 479 || !b[2] || !b[3] || b[2] > 900 || b[3] > 600) continue;
        q->x = (i32)b[0]; q->y = (i32)b[1]; q->w = (i32)b[2]; q->h = (i32)b[3]; q->tipo = (u8)(st & 0x3f); q->attivo = (st & 0x100) != 0; q->img = -1;
        if (q->tipo == 1) { if (!leggi(c + 0x74, q->t, 126) || !q->t[0]) continue; }
        else if (q->tipo == 3) {
            if (!leggi(c + 0x4c, &q->cod, 4) || (i32)q->cod < 0) continue;
            leggi(c + 0x28, &q->img, 4); leggi(c + 0x38, &w, 4); q->scelto = w != 0;
            if (t != 0x181b20) leggi(c + 0xec, q->t, 126);
            if (t == 0x181b98 || t == 0x181bd8) leggi(c + 0x884, q->u, 126);
        } else continue;                                        /* immagini e cursori: solo decorazione */
        q->t[63] = q->u[63] = 0;
        for (k = 0; q->t[k]; k++) if (q->t[k] < 32) q->t[k] = L' ';
        for (k = 0; q->u[k]; k++) if (q->u[k] < 32) q->u[k] = L' ';
        nct++;
    }
    for (k = 0; k < (u32)nct * sizeof(CTL); k++) somma = (somma ^ ((u8 *)ct)[k]) * 16777619u;
    impronta = somma ^ d; memcpy(letti, ct, sizeof ct);
    return 1;
}
/* i pulsanti senza testo: la funzione si capisce dal codice dell'immagine. "" = c'e' gia' nella barra; NULL = sconosciuto */
static const WCHAR *significato(int k) {
    static const struct { u16 k; const WCHAR *n; } s[] = {
        {52,L""},{53,L""},{110,L""},{112,L""},{140,L""},{141,L""},{342,L""},{422,L""},{457,L""},{465,L""},
        {54,L"Dal telefono"},{55,L"Dall'auto"},{56,L"Dall'auto"},{57,L"Dall'auto"},{58,L"Tutte"},{59,L"Fatte"},{60,L"Ricevute"},{61,L"Perse"},
        {104,L"Cerca indietro"},{105,L"Cerca indietro"},{106,L"Precedente"},{107,L"Successiva"},{108,L"Cerca avanti"},{109,L"Cerca avanti"},{111,L"Indietro"},{118,L"Guida"},
        {121,L"Su"},{122,L"Giù"},{126,L"Pag. prima"},{127,L"Pag. dopo"},{160,L"Precedente"},{161,L"Riproduci"},{162,L"Pausa"},{163,L"Successivo"},{165,L"Mi piace"},{166,L"Non mi piace"},
        {168,L"Pausa"},{169,L"Riproduci"},{170,L"Precedente"},{171,L"Precedente"},{172,L"Play / Pausa"},{173,L"Successivo"},{174,L"Chiama"},{188,L"Pag. prima"},{189,L"Pag. dopo"},{191,L"Cartella su"},
        {196,L"Su"},{197,L"Giù"},{199,L"Precedente"},{200,L"Play / Pausa"},{201,L"Successivo"},{205,L"Su"},{206,L"Giù"},{208,L"Microfono"},{209,L"Microfono"},{210,L"Chiama"},{211,L"Cancella"},
        {212,L"1"},{213,L"2"},{214,L"3"},{215,L"4"},{216,L"5"},{217,L"6"},{218,L"7"},{219,L"8"},{220,L"9"},{221,L"0"},{222,L"*"},{223,L"#"},{246,L"Indietro"},{325,L"Indietro"},{327,L"Su"},{328,L"Giù"},{330,L"Assistente"},
        {347,L"Indietro"},{351,L"Su"},{352,L"Giù"},{365,L"+"},{366,L"-"},{367,L"Sinistra"},{368,L"Destra"},{374,L"+"},{375,L"-"},{381,L"Centro"},{382,L"Sinistra"},{383,L"Davanti"},{384,L"Destra"},{385,L"Dietro"},
        {386,L"Centro"},{387,L"Sinistra"},{388,L"Destra"},{404,L"Elimina"},{414,L"Su"},{415,L"Giù"},{416,L"Su"},{417,L"Giù"},{426,L"Azzera"},{441,L"Pag. prima"},{442,L"Pag. dopo"},{453,L"-"},{454,L"+"},{464,L"Indietro"} };
    u32 i; for (i = 0; i < sizeof s / sizeof s[0]; i++) if (s[i].k == k) return s[i].n;
    return NULL;
}
static int tastiera(void) { int i; for (i = 0; i < nct; i++) if (ct[i].img >= 247 && ct[i].img <= 324) return 1; return 0; }
static void premiCtl(int n) {
    CTL v; int i; i32 lp;
    if (n < 0 || n >= nct) return;
    v = ct[n]; if (!leggiVista()) return;                       /* la pagina puo' essere cambiata sotto il dito: si ricontrolla */
    for (i = 0; i < nct; i++) if (ct[i].tipo == 3 && ct[i].cod == v.cod && ct[i].x == v.x && ct[i].y == v.y && ct[i].attivo) {
        lp = (i32)(((u32)(v.y + v.h / 2) & 0xffff) << 16 | ((u32)(v.x + v.w / 2) & 0xffff));
        if (pPostMessageW && pPostMessageW((HWND)vistaHwnd, WM_LBUTTONDOWN, 1, lp)) pPostMessageW((HWND)vistaHwnd, WM_LBUTTONUP, 0, lp);
        return;
    }
}
static u32 meta[3]; static int passi;
static void traPoco(int cosa, u32 ms) { dopoCosa = cosa; dopoQuando = GetTickCount() + ms; }
static void vai(u32 a, u32 b, u32 c, const WCHAR *nome) {
    copia(ultimo, nome, 400); meta[0] = a; meta[1] = b; meta[2] = c; passi = 0;
    copia(nomePag, nome, 40); nct = 0;
    if (vecchia || a == P_MAPPA) lasciaSchermo(); else { vista = V_PAGINA; attesa = GetTickCount() | 1; }
    traPoco(D_VAI, 150);
}
/* ---- desktop di Windows CE: explorer.exe dell'unita'. Renault non viene chiusa, resta sotto ---- */
static int proveDesk;
static int lanciaExplorer(const WCHAR *arg) {
    PROCESS_INFORMATION pi; memset(&pi, 0, sizeof pi);
    if (!CreateProcessW(ESPLORA, arg, NULL, NULL, FALSE, 0, NULL, NULL, NULL, &pi)) return 0;
    CloseHandle(pi.hThread); CloseHandle(pi.hProcess); return 1;
}
static void desktop(void) {
    if (GetFileAttributesW(ESPLORA) == 0xFFFFFFFFu) { messaggio(L"Desktop non trovato", ESPLORA, vista); return; }
    if (!cercaPid(L"explorer.exe") && !lanciaExplorer(NULL)) { messaggio(L"Il desktop non parte", L"Windows CE non ha avviato explorer.exe.", vista); return; }
    copia(ultimo, L"Desktop", 400); vista = V_HOME; proveDesk = 0; inDesktop = 1; creaTasto(); lasciaSchermo(); inCima(); traPoco(D_DESKTOP, 400);
}
/* il desktop nasce dietro a tutto: lo si porta avanti. Se non basta, si apre una finestra dei file, che sta davanti */
static void passoDesktop(void) {
    HWND d = pFindWindowW ? pFindWindowW(L"DesktopExplorerWindow", NULL) : NULL, b = pFindWindowW ? pFindWindowW(L"HHTaskBar", NULL) : NULL, c; DWORD p;
    if (!inDesktop) return;
    if (d && pSetWindowPos) { pSetWindowPos(d, NULL, 0, 0, 0, 0, 0x13); SetForegroundWindow(d); }
    if (b && pSetWindowPos) pSetWindowPos(b, (HWND)-1, 0, 0, 0, 0, 0x13);
    inCima();
    c = pWindowFromPoint ? pWindowFromPoint(W / 2, H / 2) : NULL; p = cercaPid(L"explorer.exe");
    if (d && (!c || (p && pidDi(c) == p))) { nota(L"; davanti"); return; }
    if (++proveDesk < 8) { traPoco(D_DESKTOP, 700); return; }
    nota(lanciaExplorer(L"\\") ? L"; resta dietro, apro i file" : L"; resta dietro");
}
static void spenta(void) { messaggio(L"Interfaccia Renault spenta", L"Dal desktop CE non gira: riavvia e usa l'avvio da chiavetta.", vista); }
static void premi(int t) {
    if (!renault()) { spenta(); return; }
    if (t == T_RADIO) { vai(P_RADIO, 0, 0, L"Radio"); return; }
    if (t == T_MEDIA) { vai(P_MEDIA, 0, 0, L"Media"); return; }
    if (t == T_TELEFONO) { vai(P_TEL, 0, 0, L"Telefono"); return; }
    copia(ultimo, L"Cambia sorgente", 200); lasciaSchermo(); tastoFisico(t); traPoco(D_PAGINA, 1000);
}
static void mappa(void) {
    if (!renault()) { spenta(); return; }
    if (!trova(L"NAVI")) { messaggio(L"Navigatore non pronto", L"Attendi che finisca di avviarsi, poi riprova.", vista); return; }
    vai(P_MAPPA, P_NAV, 0, L"Mappa");
}
/* piano B, se la memoria di AppMain non si legge: i comandi della versione 5 */
static void ripiego(void) {
    int s; HWND h; u32 m;
    nota(L"; ripiego"); if (vista == V_PAGINA) { vista = V_HOME; lasciaSchermo(); }
    if (meta[0] == P_MAPPA) {
        h = trova(L"NAVI"); m = pRegisterWindowMessageW ? pRegisterWindowMessageW(L"SYSTEMtoNAVI") : 0;
        if (h && m && pPostMessageW) { SetForegroundWindow(h); pPostMessageW(h, m, 2005, 0); traPoco(D_MAPPA, 1200); }   /* prima davanti, poi il comando */
    } else if (meta[0] == P_TEL) tastoFisico(T_TELEFONO);
    else if (meta[0] == P_RADIO || meta[0] == P_MEDIA) {
        s = sorgente();
        if (!(meta[0] == P_RADIO ? s >= 1 && s <= 3 : s >= 4 && s != 8 && s != 10)) tastoFisico(meta[0] == P_RADIO ? T_RADIO : T_MEDIA);
        traPoco(D_PAGINA, 1000);
    }
}
/* un passo per volta verso la Home Renault, poi il pulsante voluto */
static void passoVai(void) {
    u32 i;
    if (++passi > 7 || !leggiPagina()) { notaN(L"; pagina non letta al passo ", passi); ripiego(); return; }
    notaN(L"; pagina ", (int)pag.gestore);
    if (pag.avviso) { nota(L" con avviso"); return; }           /* c'e' un avviso da leggere: decide chi guida */
    if (mappaAccesa() == 1 && passi < 3) { aMgrSys(3003, 2); traPoco(D_VAI, 800); return; }     /* dalla mappa alla Home, come il suo tasto */
    if (pag.gestore == G_HOME) {
        for (i = 0; i < 3; i++) if (meta[i] && premiCodice(meta[i])) return;
        nota(L"; pulsante assente"); ripiego(); return;
    }
    for (i = 0; i < sizeof tornaHome / sizeof tornaHome[0]; i++)
        if (tornaHome[i].gestore == pag.gestore && premiCodice(tornaHome[i].casa)) { traPoco(D_VAI, 600); return; }
    aMgrSys(3011, 0); traPoco(D_VAI, 900);                      /* pagina senza tasto Home: prima quella audio, che ce l'ha */
}
static void continua(void) {
    int c = dopoCosa, a; HWND h;
    if (!c || (i32)(GetTickCount() - dopoQuando) < 0) return;
    dopoCosa = D_NIENTE;
    if ((!fuori && vista != V_PAGINA) || camera) { if (c != D_ESITO) diario(ultimo, L"; interrotto"); return; }     /* siamo già tornati alla Home, o in retromarcia: lasciar perdere */
    if (c == D_ESITO) {                                         /* dove siamo arrivati davvero: serve a capire i guasti */
        nota(L"; esito: pagina "); if (leggiPagina()) numero(ultimo, pag.gestore, 1, 400); else nota(L"?");
        if (pag.avviso) nota(L" con avviso");
        notaN(L", livello ", mappaAccesa()); diario(ultimo, L""); return;
    }
    if (c == D_DESKTOP) passoDesktop();
    else if (c == D_VAI) passoVai();
    else if (c == D_PAGINA) aMgrSys(3011, 0);
    else if ((h = trova(L"NAVI")) != NULL) {
        a = mappaAccesa(); notaN(L"; livello ", a);
        if (!a) aMgrSys(3003, 0);                               /* il navigatore non ha risposto da solo */
        SetForegroundWindow(h);
    }
    if (!dopoCosa) traPoco(D_ESITO, 2500);
}
/* ogni 0,3 secondi: rilegge la pagina e ridisegna solo se e' cambiata */
static void seguiPagina(void) {
    static u32 prima, avvisoVisto; static int errori; int ok;
    if (vecchia || camera || fuori) return;
    if (vista != V_PAGINA) {                                    /* un avviso nuovo (es. una chiamata) si mostra da solo */
        if (vista == V_SFOGLIA || vista == V_CONFERMA || dopoCosa || !leggiPagina()) return;
        if (pag.avviso && pag.avviso != avvisoVisto) { copia(nomePag, L"Avviso", 40); vista = V_PAGINA; attesa = 0; diario(L"avviso mostrato", L""); InvalidateRect(wnd, NULL, FALSE); }
        avvisoVisto = pag.avviso; return;
    }
    ok = leggiVista(); if (ok) { errori = 0; avvisoVisto = pag.avviso; }
    if (attesa && !dopoCosa && (i32)(GetTickCount() - attesa) > 1500 && !(ok && pag.gestore == G_HOME && (i32)(GetTickCount() - attesa) < 5000)) attesa = 0;
    if (ok && attesa && pag.gestore != G_HOME && dopoCosa != D_VAI) attesa = 0;
    if (ok && pag.avviso) attesa = 0;
    if (attesa) { nct = 0; return; }
    if (!ok) { if (++errori < 10) return; errori = 0; diario(L"pagina non leggibile, grafica Renault", L""); vista = V_HOME; lasciaSchermo(); return; }
    if (mappaAccesa() == 1 || (!pag.avviso && !nct) || tastiera()) { diario(L"pagina lasciata alla grafica Renault", L""); vista = V_HOME; lasciaSchermo(); return; }
    if (pag.gestore == G_HOME && !pag.avviso) { vista = V_HOME; InvalidateRect(wnd, NULL, FALSE); return; }
    if (impronta != prima) {
        static u32 gest; prima = impronta;
        if (gest != pag.gestore) { gest = pag.gestore; if (pSetWindowPos) pSetWindowPos(wnd, NULL, 0, 0, 0, 0, 0x13); }   /* la pagina nuova ci puo' essere salita sopra */
        if (giu < 0) InvalidateRect(wnd, NULL, FALSE);
    }
}
static void mostraFinestra(HWND h) { lasciaSchermo(); SetForegroundWindow(h); }
static void apriCollega(int k) { sezione = k; leggiFinestre(); vista = V_COLLEGA; }
static void apriSezione(int k) {
    static WCHAR l[MAX_PATH]; int i, j, n; HWND meglio = NULL;
    if (legame[k][0] == L'\\') { avvia(legame[k]); return; }
    if (!legame[k][0]) {
        if (k == S_MAPPA) { mappa(); return; }
        if (k == S_AA) { apriCollega(k); return; }
        if (k == S_AUDIO) { vista = V_AUDIO; return; }
        if (k == S_TEL) { premi(T_TELEFONO); return; }
        if (renault()) vai(P_VEICOLO, P_ECO, P_4X4, L"Auto"); else spenta();
        return;
    }
    leggiFinestre();
    for (n = 0, j = 0; legame[k][n]; n++) if (legame[k][n] == L'\t' && ++j == 2) break;       /* fin qui: exe e classe */
    for (i = 0; i < nfin; i++) {
        legaFinestra(l, &fin[i]);
        if (uguali(l, legame[k])) { meglio = fin[i].h; break; }                              /* anche il titolo coincide */
        for (j = 0; j <= n && l[j] && l[j] == legame[k][j]; j++) ;
        if (j > n && !meglio) meglio = fin[i].h;
    }
    if (meglio) mostraFinestra(meglio);
    else messaggio(L"Finestra non trovata", L"Ora non è aperta. Per cambiarla: Impostazioni, Collegamenti.", vista);
}
static HANDLE rapF;
static BOOL rigaFinestra(HWND h, i32 u) {
    static WCHAR r[400], t[120]; DWORD p = 0; (void)u;
    copia(r, L"pid ", 400); if (pGetWindowThreadProcessId) pGetWindowThreadProcessId(h, &p);
    numero(r, p, 1, 400); unisci(r, pIsWindowVisible && pIsWindowVisible(h) ? L"  visibile   " : L"  nascosta   ", 400);
    t[0] = 0; if (pGetClassNameW) pGetClassNameW(h, t, 119);
    unisci(r, L"classe \"", 400); unisci(r, t, 400);
    t[0] = 0; if (pGetWindowTextW) pGetWindowTextW(h, t, 119);
    unisci(r, L"\"  titolo \"", 400); unisci(r, t, 400); unisci(r, L"\"", 400);
    scriviRiga(rapF, r); return TRUE;
}
static void elenchi(void) {
    static PROCESSENTRY32 e; static WCHAR r[600]; HANDLE s; BOOL ok;
    copia(r, L"Schermo ", 400); numero(r, (u32)W, 1, 400); unisci(r, L" x ", 400); numero(r, (u32)H, 1, 400);
    scriviRiga(rapF, r);
    copia(r, L"Ultimo comando: ", 400); unisci(r, ultimo[0] ? ultimo : L"nessuno", 600); scriviRiga(rapF, r);
    copia(r, L"Finestre Renault: AppMain ", 400); unisci(r, trova(L"AppMain") ? L"si" : L"no", 400); unisci(r, L", MgrSys ", 400); unisci(r, trova(L"MgrSys") ? L"si" : L"no", 400);
    unisci(r, L", NAVI ", 400); unisci(r, trova(L"NAVI") ? L"si" : L"no", 400); unisci(r, stessaVersione() ? L"; AppMain 9.1.3" : L"; AppMain diverso", 400); scriviRiga(rapF, r);
    scriviRiga(rapF, L""); scriviRiga(rapF, L"PROCESSI");
    if (pSnapshot && pFirst && pNext && pCloseSnapshot && (s = pSnapshot(TH32CS_SNAPPROCESS, 0)) != INVALID_HANDLE_VALUE && s) {
        memset(&e, 0, sizeof e); e.dwSize = sizeof e;
        for (ok = pFirst(s, &e); ok; e.dwSize = sizeof e, ok = pNext(s, &e)) {
            copia(r, L"pid ", 400); numero(r, e.th32ProcessID, 1, 400); unisci(r, L"  ", 400); unisci(r, e.szExeFile, 400); scriviRiga(rapF, r);
        }
        pCloseSnapshot(s);
    } else scriviRiga(rapF, L"non disponibili");
    scriviRiga(rapF, L""); scriviRiga(rapF, L"FINESTRE");
    if (pEnumWindows) pEnumWindows(rigaFinestra, 0); else scriviRiga(rapF, L"non disponibili");
}
static void rapporto(void) {
    rapF = nuovoFile(L"homeprova_rapporto.txt");
    if (rapF == INVALID_HANDLE_VALUE) { messaggio(L"Rapporto non salvato", L"Non riesco a scrivere nella cartella del programma.", V_IMP); return; }
    elenchi(); FlushFileBuffers(rapF); CloseHandle(rapF);
    messaggio(L"Rapporto salvato", L"homeprova_rapporto.txt, nella cartella del programma.", V_IMP);
}
/* diario dell'avvio da chiavetta: una riga per ogni cambiamento, subito scritta */
static HANDLE diaF = INVALID_HANDLE_VALUE;
static u32 diaT0;
static void diario(const WCHAR *testo, const WCHAR *altro) {
    static WCHAR r[480]; static int righe;
    if (diaF == INVALID_HANDLE_VALUE || ++righe > 400) return;
    r[0] = 0; numero(r, (GetTickCount() - diaT0) / 1000, 3, 480); unisci(r, L" s  ", 480); unisci(r, testo, 480); unisci(r, altro, 480);
    scriviRiga(diaF, r); FlushFileBuffers(diaF);
}

/* ---- scelta dei file ---- */
static void leggiDir(void) {
    static FINDDATA d; WCHAR p[MAX_PATH]; HANDLE h; int giro, cartellaQ;
    nfile = pagina = 0;
    for (giro = 0; giro < 2; giro++) {                          /* prima le cartelle, poi i programmi */
        copia(p, dir, MAX_PATH); unisci(p, L"*", MAX_PATH);
        h = FindFirstFileW(p, &d);
        if (h == INVALID_HANDLE_VALUE) continue;
        do {
            cartellaQ = (d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
            if (d.cFileName[0] == L'.' || cartellaQ != !giro || (!cartellaQ && !eExe(d.cFileName))) continue;
            if (lung(d.cFileName) >= NOMELEN || lung(dir) + lung(d.cFileName) + 3 >= MAX_PATH) continue;
            if (nfile < MAXFILE) { copia(nomi[nfile], d.cFileName, NOMELEN); eDir[nfile++] = (u8)cartellaQ; }
        } while (FindNextFileW(h, &d));
        FindClose(h);
    }
}
/* la prima parte del percorso: \Chiavetta\ */
static void radice(WCHAR *d, const WCHAR *p) { int i = 1; copia(d, p, MAX_PATH); while (d[i] && d[i] != L'\\') i++; if (d[i]) d[i + 1] = 0; }
static void aggiungi(void) {
    int i;
    if (sezione >= 0) {
        copia(legame[sezione], scelto, MAX_PATH); sezione = -1; vista = V_IMP; gruppo = 2;
        if (!salva()) messaggio(L"Collegamento non salvato", L"Resta fino alla chiusura. Controlla che la chiavetta non sia protetta.", V_IMP);
        return;
    }
    for (i = 0; i < napp; i++) if (uguali(app[i], scelto)) { vista = V_APP; return; }
    if (napp < MAXAPP) copia(app[napp++], scelto, MAX_PATH);
    vista = V_APP;
    if (!salva()) messaggio(L"Elenco non salvato", L"L'app resta fino alla chiusura. Controlla che la chiavetta non sia protetta.", V_APP);
}
static void scegliFile(int i) {
    WCHAR mia[MAX_PATH];
    if (i >= nfile) return;
    if (eDir[i]) { unisci(dir, nomi[i], MAX_PATH); unisci(dir, L"\\", MAX_PATH); leggiDir(); return; }
    copia(scelto, dir, MAX_PATH); unisci(scelto, nomi[i], MAX_PATH);
    if (vietato(scelto)) { messaggio(L"App bloccata", L"Il nome sembra quello di un aggiornamento o di un ripristino.", V_SFOGLIA); return; }
    if (uguali(nomi[i], mioNome)) { messaggio(L"Sono io", L"Questa è la Home che stai già usando.", V_SFOGLIA); return; }
    radice(mia, cartella);
    if (inizia(scelto, mia)) aggiungi(); else vista = V_CONFERMA;
}

/* ---- disposizione: ogni schermata è un elenco di voci ---- */
static VOCE *voce(int x, int y, int w, int h, u32 bg, u32 fg, const WCHAR *a, int sa, int act, int arg) {
    VOCE *v = &voci[nvoci < 79 ? nvoci++ : 79];
    v->r.left = x; v->r.top = y; v->r.right = x + w; v->r.bottom = y + h; v->bg = bg; v->fg = v->fg2 = fg;
    copia(v->a, a ? a : L"", MAX_PATH); v->b[0] = 0; v->sa = sa; v->sb = 20; v->centro = 0; v->act = act; v->arg = arg; v->ico = NULL;
    return v;
}
static void sotto(VOCE *v, const WCHAR *b, u32 fg) { copia(v->b, b, MAX_PATH); v->fg2 = fg; }
static void scriviOra(WCHAR *d, const ORA *t) { d[0] = 0; numero(d, t->ora, 2, 20); unisci(d, L":", 20); numero(d, t->minuto, 2, 20); }
static void tastoApp(int i, int x, int y, int w, int h, int togli) {
    WCHAR t[64]; VOCE *v; titolo(t, app[i]);
    v = voce(x, y, w, h, cTasto(), cTesto(), t, 26, A_AVVIA, i);
    sotto(v, togli ? L"Togli" : file(app[i]), togli && !giorno ? AMBRA : cGrigio());
}
static void riga(int i, const WCHAR *nome, const WCHAR *val, int act, int arg) {
    VOCE *v; int y = 64 + i * 81;
    voce(312, y, 236, 74, NESSUNO, cTesto(), nome, 23, A_NO, 0);
    v = voce(556, y, 228, 74, cTasto(), cTesto(), val, 24, act, arg); v->centro = 1;
}
static int dentro(const CTL *a, const CTL *b) { int cx = a->x + a->w / 2, cy = a->y + a->h / 2; return cx >= b->x && cx < b->x + b->w && cy >= b->y && cy < b->y + b->h; }
/* "+" e "-" da soli non dicono niente: si aggiunge il testo piu' vicino, se non e' un numero */
static void aCosa(CTL *q) {
    int i, m = 200000, k = -1, dx, dy;
    for (i = 0; i < nct; i++) if (ct[i].tipo == 1 && (ct[i].t[0] > 0x40)) {
        dx = ct[i].x + ct[i].w / 2 - q->x - q->w / 2; dy = 2 * (ct[i].y + ct[i].h / 2 - q->y - q->h / 2);
        if (dx * dx + dy * dy < m) { m = dx * dx + dy * dy; k = i; }
    }
    if (k >= 0 && !q->u[0]) copia(q->u, ct[k].t, 64);
}
/* immagini senza nome: annotate una volta sola nel diario, per completare la tabella */
static void annota(int img) {
    static i32 gia[32]; static int n; int i; WCHAR t[12];
    for (i = 0; i < n; i++) if (gia[i] == img) return;
    if (n < 32) { gia[n++] = img; t[0] = 0; if (img >= 0) numero(t, (u32)img, 1, 12); diario(L"pulsante senza nome, immagine ", img >= 0 ? t : L"assente"); }
}
static void disponiPagina(void) {
    static u8 righe[96], tasti[96], lato[96], testi[96]; int nr = 0, nt = 0, nl = 0, ne = 0, i, j, k, x, y, w, h, col, rig; VOCE *v; const WCHAR *s;
    if (attesa || !nct) { voce(108, 200, 676, 60, NESSUNO, cGrigio(), L"Apro la pagina...", 30, A_NO, 0); return; }
    memcpy(ct, letti, sizeof ct);                               /* sotto si modificano i testi: si parte sempre dalla lettura */
    for (i = 0; i < nct; i++) if (ct[i].tipo == 3) {
        CTL *q = &ct[i];
        for (j = 0; j < nct; j++) if (ct[j].tipo == 1 && !ct[j].usato && dentro(&ct[j], q)) {      /* il testo sopra il pulsante e' il suo nome */
            ct[j].usato = 1; if (!q->t[0]) copia(q->t, ct[j].t, 64); else if (!q->u[0] && !uguali(q->t, ct[j].t)) copia(q->u, ct[j].t, 64);
        }
        s = significato(q->img); if (s && !s[0]) continue;
        if (!q->t[0]) {
            if (!s && !q->u[0]) annota(q->img);
            copia(q->t, s ? s : q->u[0] ? q->u : L"Altro", 64);
            if (s && ((!s[1] && (s[0] == L'+' || s[0] == L'-')) || uguali(s, L"Sinistra") || uguali(s, L"Destra"))) aCosa(q);
        }
        if (uguali(q->t, q->u)) q->u[0] = 0;
        if (s && (uguali(s, L"Su") || uguali(s, L"Giù") || uguali(s, L"Indietro"))) lato[nl++] = (u8)i;
        else if (q->w >= 330) righe[nr++] = (u8)i; else tasti[nt++] = (u8)i;
    }
    for (i = 0; i < nct; i++) if (ct[i].tipo == 1 && !ct[i].usato && ct[i].y + ct[i].h > 44) {
        for (j = ne++; j > 0 && (ct[testi[j - 1]].y > ct[i].y + 8 || (ct[testi[j - 1]].y > ct[i].y - 8 && ct[testi[j - 1]].x > ct[i].x)); j--) testi[j] = testi[j - 1];
        testi[j] = (u8)i;
    }
    for (i = 0; i + 1 < ne; i++) {                              /* "Bassi" e "+2" sulla stessa riga diventano un testo solo */
        CTL *a = &ct[testi[i]], *b = &ct[testi[i + 1]]; int dy = a->y + a->h / 2 - b->y - b->h / 2;
        if (dy > 8 || dy < -8 || a->t[0] <= 0x40 || lung(b->t) > 5 || b->t[0] > 0x39) continue;
        unisci(a->t, L"  ", 64); unisci(a->t, b->t, 64);
        for (ne--, j = i + 1; j < ne; j++) testi[j] = testi[j + 1];
    }
    /* colonna di destra: scorrere e tornare indietro */
    for (i = 0; i < nl && i < 4; i++) { v = voce(688, 64 + i * 84, 96, 76, cTasto(), cTesto(), ct[lato[i]].t, 22, ct[lato[i]].attivo ? A_CTL : A_NO, lato[i]); v->centro = 1; if (!ct[lato[i]].attivo) v->fg = cGrigio(); }
    w = nl ? 572 : 680; y = 64;
    if (nr) {                                                   /* elenco */
        k = nt ? 336 : 400;
        if (ne) {
            static WCHAR l[200]; l[0] = 0;
            for (i = 0; i < ne && lung(l) < 60; i++) { if (i) unisci(l, L"   ", 200); unisci(l, ct[testi[i]].t, 200); }
            voce(108, y - 6, w - 8, 32, NESSUNO, cGrigio(), l, 20, A_NO, 0); y += 30; k -= 30;
        }
        h = k / nr; if (h > 74) h = 74;
        for (i = 0; i < nr; i++) {
            CTL *q = &ct[righe[i]]; u32 bg = q->scelto ? AMBRA : cTasto();
            v = voce(104, y + i * h, w, h - 6, bg, q->scelto ? NERO : q->attivo ? cTesto() : cGrigio(), q->t, h < 50 ? 20 : 25, q->attivo ? A_CTL : A_NO, righe[i]);
            if (q->u[0] && h >= 62) { sotto(v, q->u, q->scelto ? NERO : cGrigio()); v->sb = 17; }
        }
        y += nr * h;
    } else if (ne) {                                            /* riquadro con i testi: il piu' alto e' il principale */
        int max = 0; k = !nt ? 400 : nt > 12 ? 90 : nt > 8 ? 150 : 210; if (ne > 8) ne = 8;
        for (i = 1; i < ne; i++) if (ct[testi[i]].h > ct[testi[max]].h) max = i;
        voce(104, y, w, k - 8, cScheda(), cTesto(), L"", 20, A_NO, 0);
        col = ne > 5 || (k < 160 && ne > 3) ? 2 : 1;
        if (k < 100) voce(124, y + 10, w - 40, k - 28, NESSUNO, cTesto(), ct[testi[max]].t, 40, A_NO, 0);
        else {
            voce(124, y + 6, w - 40, k < 160 ? 56 : 70, NESSUNO, cTesto(), ct[testi[max]].t, lung(ct[testi[max]].t) > 22 ? 32 : 48, A_NO, 0);
            for (i = j = 0; i < ne; i++) if (i != max) {
                x = 124 + (j % col) * ((w - 40) / col); rig = y + (k < 160 ? 66 : 82) + j / col * 32;
                if (rig + 30 < y + k - 8) voce(x, rig, (w - 40) / col - 8, 30, NESSUNO, cGrigio(), ct[testi[i]].t, 22, A_NO, 0);
                j++;
            }
        }
        y += k;
    }
    if (nt) {                                                   /* gli altri pulsanti, in una griglia che riempie lo spazio */
        k = 468 - y; if (nt > 30) nt = 30;
        col = nt <= 3 ? nt : nt == 4 ? 4 : nt <= 6 ? 3 : nt <= 8 ? 4 : nt <= 15 ? 5 : 6; rig = (nt + col - 1) / col;
        h = k / rig; if (h > 110) h = 110; if (nl && y < 64 + nl * 84) x = w; else x = 680;
        for (i = 0; i < nt; i++) {
            CTL *q = &ct[tasti[i]];
            v = voce(104 + i % col * (x + 8) / col, y + i / col * h, (x + 8) / col - 8, h - 8, q->scelto ? AMBRA : cTasto(), q->scelto ? SOPRA : q->attivo ? cTesto() : cGrigio(), q->t,
                     lung(q->t) == 1 ? 34 : lung(q->t) * 12 > (x + 8) / col - 20 ? 17 : 22, q->attivo ? A_CTL : A_NO, tasti[i]);
            v->centro = 1;
            if (q->u[0] && h >= 66) { sotto(v, q->u, q->scelto ? NERO : cGrigio()); v->sb = 16; }
            else if (h >= 60 && lung(q->t) * 9 > (x + 8) / col - 16) {      /* nome lungo: due righe, spezzato a uno spazio */
                for (j = k = 0; q->t[k]; k++) if (q->t[k] == L' ' && (!j || k <= lung(q->t) / 2 + 2)) j = k;
                if (j) { copia(v->b, q->t + j + 1, 64); v->a[j] = 0; v->sa = v->sb = 17; }
            }
        }
    }
}
static void disponi(void) {
    static const WCHAR *const gg[] = { L"Domenica", L"Lunedì", L"Martedì", L"Mercoledì", L"Giovedì", L"Venerdì", L"Sabato" };
    static const WCHAR *const mm[] = { L"gennaio", L"febbraio", L"marzo", L"aprile", L"maggio", L"giugno", L"luglio", L"agosto", L"settembre", L"ottobre", L"novembre", L"dicembre" };
    static const Icona *const ib[] = { &icoHome, &icoMappa, &icoAudio, &icoTel, &icoAuto };
    WCHAR t[MAX_PATH], o[20]; ORA ora; VOCE *v; int i, imp = vista == V_IMP || vista == V_INFO || vista == V_COLORE || vista == V_MISURA;
    memset(&ora, 0, sizeof ora); if (pGetLocalTime) pGetLocalTime(&ora);
    if (pGetLocalTime) scriviOra(o, &ora); else copia(o, L"--:--", 20);
    nvoci = 0;
    for (i = 0; i < 5; i++) {
        int on = vista == V_AUDIO ? i == 1 + S_AUDIO : vista == V_PAGINA ? i == (meta[0] == P_RADIO || meta[0] == P_MEDIA ? 1 + S_AUDIO : meta[0] == P_TEL ? 1 + S_TEL : meta[0] == P_VEICOLO ? 1 + S_AUTO : 9) : !i && !imp && vista != V_COLLEGA;
        v = voce(0, (i ? i - 1 : 4) * 96, 88, 96, on ? AMBRA : cBarra(), on ? SOPRA : cGrigio(), i ? nomeSez[i - 1] : L"Home", 17, i ? A_SEZIONE : A_HOME, i - 1);
        v->ico = ib[i]; v->centro = 1;
    }
    copia(t, vista == V_HOME ? L"Home" : vista == V_IMP ? L"Impostazioni" : vista == V_INFO ? L"Informazioni" : vista == V_COLORE || vista == V_MISURA ? L"Colore" : vista == V_AUDIO ? L"Audio" : vista == V_PAGINA ? nomePag : L"App", 80);
    if (vista == V_COLLEGA || (sezione >= 0 && (vista == V_SFOGLIA || vista == V_CONFERMA))) { copia(t, L"Collega ", 80); unisci(t, nomeSez[sezione], 80); }
    else if (vista == V_SFOGLIA || vista == V_CONFERMA) copia(t, L"Aggiungi app", 80);
    else if (vista == V_MSG) t[0] = 0;
    voce(108, 0, 440, 56, NESSUNO, cTesto(), t, 26, A_NO, 0);
    if (vista != V_HOME) voce(616, 0, 104, 56, NESSUNO, cTesto(), o, 32, A_NO, 0);
    v = voce(728, 0, 72, 56, imp ? AMBRA : cFondo(), imp ? SOPRA : cTesto(), L"", 20, A_IMP, 0); v->ico = &icoImp;
    switch (vista) {
    case V_PAGINA:
        v = voce(440, 8, 164, 40, cTasto(), cTesto(), L"Vista Renault", 20, A_TASTO, -1); v->centro = 1;
        disponiPagina(); break;
    case V_HOME:
        voce(104, 56, 404, 304, cScheda(), cTesto(), L"", 20, A_NO, 0);
        voce(124, 90, 380, 150, NESSUNO, cTesto(), o, 132, A_NO, 0);
        t[0] = 0;
        if (pGetLocalTime && ora.giornoset < 7 && ora.mese >= 1 && ora.mese <= 12) {
            copia(t, gg[ora.giornoset], 80); unisci(t, L" ", 80); numero(t, ora.giorno, 1, 80); unisci(t, L" ", 80); unisci(t, mm[ora.mese - 1], 80);
        }
        voce(124, 270, 380, 60, NESSUNO, cGrigio(), t, 30, A_NO, 0);
        v = voce(520, 56, 264, 146, cScheda(), cTesto(), L"Android Auto", 28, A_SEZIONE, S_AA); sotto(v, legame[S_AA][0] ? L"Tocca per aprire" : L"Da collegare", cGrigio());
        v = voce(520, 214, 264, 146, cScheda(), cTesto(), L"Tutte le app", 28, A_APP, 0);
        t[0] = 0; numero(t, (u32)napp, 1, 80); unisci(t, napp == 1 ? L" programma" : L" programmi", 80); sotto(v, t, cGrigio());
        for (i = 0; i < 3 && i < napp; i++) tastoApp(i, 104 + i * 196, 372, 184, 92, 0);
        if (!napp) { v = voce(104, 372, 576, 92, cTasto(), cTesto(), L"Nessuna app", 26, A_AGGIUNGI, 0); sotto(v, L"Tocca + per scegliere un programma", cGrigio()); }
        v = voce(692, 372, 92, 92, AMBRA, SOPRA, L"", 20, napp ? A_APP : A_AGGIUNGI, 0); v->ico = &icoPiu;
        break;
    case V_APP:
        voce(108, 56, 480, 72, NESSUNO, cGrigio(), modifica ? L"Tocca un'app per toglierla" : L"Tocca un'app per avviarla", 24, A_NO, 0);
        if (napp) { v = voce(608, 56, 176, 72, modifica ? AMBRA : cTasto(), modifica ? SOPRA : cTesto(), modifica ? L"Fine" : L"Modifica", 24, A_MODIFICA, 0); v->centro = 1; }
        for (i = 0; i < napp; i++) tastoApp(i, 104 + i % 3 * 229, 140 + i / 3 * 110, 222, 103, modifica);
        if (napp < MAXAPP && !modifica) { v = voce(104 + i % 3 * 229, 140 + i / 3 * 110, 222, 103, AMBRA, SOPRA, L"+ Aggiungi", 26, A_AGGIUNGI, 0); v->centro = 1; }
        break;
    case V_SFOGLIA:
        v = voce(104, 56, 164, 72, cTasto(), cTesto(), dir[1] ? L"Su" : L"Annulla", 24, dir[1] ? A_SU : sezione >= 0 ? A_IMP : A_APP, 0); v->centro = 1;
        voce(284, 56, 320, 72, NESSUNO, cGrigio(), dir[1] ? dir : L"Tutte le memorie", 22, A_NO, 0);
        if (nfile > 6) {
            copia(t, L"Pag. ", 80); numero(t, (u32)pagina + 1, 1, 80); unisci(t, L" di ", 80); numero(t, (u32)(nfile + 5) / 6, 1, 80);
            v = voce(620, 56, 164, 72, cTasto(), cTesto(), t, 24, A_PAGINA, 0); v->centro = 1;
        }
        for (i = pagina * 6; i < nfile && i < pagina * 6 + 6; i++) {
            v = voce(104 + i % 6 % 2 * 344, 140 + i % 6 / 2 * 110, 336, 103, cTasto(), cTesto(), nomi[i], 26, A_FILE, i);
            sotto(v, eDir[i] ? L"Cartella" : L"Programma", cGrigio());
        }
        if (!nfile) voce(108, 150, 676, 80, NESSUNO, cTesto(), L"Qui non ci sono cartelle o programmi", 28, A_NO, 0);
        break;
    case V_CONFERMA:
        voce(108, 90, 676, 60, NESSUNO, cTesto(), file(scelto), 40, A_NO, 0);
        voce(108, 160, 676, 40, NESSUNO, cGrigio(), L"Non è sulla tua chiavetta: può essere un programma di sistema.", 22, A_NO, 0);
        voce(108, 200, 676, 40, NESSUNO, cGrigio(), L"Avviarlo potrebbe bloccare l'unità fino al riavvio.", 22, A_NO, 0);
        v = voce(104, 360, 334, 104, AMBRA, SOPRA, L"Annulla", 28, A_SU, 1); v->centro = 1;
        v = voce(450, 360, 334, 104, cTasto(), cTesto(), L"Aggiungi comunque", 28, A_CONFERMA, 0); v->centro = 1;
        break;
    case V_INFO: {
        MEMORYSTATUS m; memset(&m, 0, sizeof m); m.dwLength = sizeof m; GlobalMemoryStatus(&m);
        copia(t, L"Schermo: ", 200); numero(t, (u32)W, 1, 200); unisci(t, L" x ", 200); numero(t, (u32)H, 1, 200);
        voce(108, 64, 676, 44, NESSUNO, cTesto(), t, 26, A_NO, 0);
        copia(t, L"Memoria libera: ", 200); numero(t, m.dwAvailPhys >> 20, 1, 200); unisci(t, L" MB su ", 200); numero(t, m.dwTotalPhys >> 20, 1, 200);
        voce(108, 108, 676, 44, NESSUNO, cTesto(), t, 26, A_NO, 0);
        copia(t, L"Tocchi ricevuti: ", 200); numero(t, (u32)tocchi, 1, 200);
        voce(108, 152, 676, 44, NESSUNO, cTesto(), t, 26, A_NO, 0);
        copia(t, L"Ora: ", 200); unisci(t, pGetLocalTime ? L"sì" : L"no", 200); unisci(t, L"   Processi: ", 200); unisci(t, pSnapshot ? L"sì" : L"no", 200);
        unisci(t, L"   Finestre: ", 200); unisci(t, pEnumWindows ? L"sì" : L"no", 200);
        voce(108, 196, 676, 44, NESSUNO, cTesto(), t, 26, A_NO, 0);
        copia(t, L"Interfaccia Renault: ", 200); unisci(t, !renault() ? L"spenta" : stessaVersione() ? L"9.1.3" : L"altra versione", 200);
        unisci(t, L"   Retrocamera: ", 200); unisci(t, pFindWindowW && pFindWindowW(L"RVC WND", NULL) ? L"sì" : L"no", 200);
        voce(108, 240, 676, 44, NESSUNO, cTesto(), t, 26, A_NO, 0);
        copia(t, automatico ? L"Avvio da chiavetta: " : L"Avvio a mano: ", MAX_PATH); unisci(t, cartella, MAX_PATH);
        voce(108, 284, 676, 44, NESSUNO, cGrigio(), t, 22, A_NO, 0);
        v = voce(104, 360, 334, 104, cTasto(), cTesto(), L"Indietro", 28, A_IMP, 0); v->centro = 1;
        v = voce(450, 360, 334, 104, cTasto(), cTesto(), L"Salva rapporto", 28, A_RAPPORTO, 0); v->centro = 1;
        break; }
    case V_COLORE:
        for (i = 0; i < 12; i++) {
            u32 c = i < 11 ? tinte[i].c : cTasto(); int on = i < 11 ? c == evidenza : uguali(nomeTinta(), L"Su misura");
            v = voce(104 + i % 4 * 172, 64 + i / 4 * 136, 164, 128, c, i < 11 ? sopra(c) : cTesto(), i < 11 ? tinte[i].nome : L"Su misura", 24, i < 11 ? A_TINTA : A_MISURA, i);
            sotto(v, on ? L"In uso" : i < 11 ? L"" : L"Scegli tu", v->fg);
        }
        break;
    case V_MISURA:
        for (i = 0; i < 3; i++) {
            static const WCHAR *const n[] = { L"Rosso", L"Verde", L"Blu" };
            int q = (int)(evidenza >> i * 8 & 255); t[0] = 0; numero(t, (u32)(q * 100 + 127) / 255, 1, 20); unisci(t, L"%", 20);
            voce(108, 64 + i * 92, 130, 84, NESSUNO, cTesto(), n[i], 26, A_NO, 0);
            v = voce(240, 64 + i * 92, 100, 84, cTasto(), q ? cTesto() : cGrigio(), L"-", 40, q ? A_PIUMENO : A_NO, i * 2); v->centro = 1;
            v = voce(348, 64 + i * 92, 100, 84, NESSUNO, cTesto(), t, 26, A_NO, 0); v->centro = 1;
            v = voce(456, 64 + i * 92, 100, 84, cTasto(), q < 255 ? cTesto() : cGrigio(), L"+", 40, q < 255 ? A_PIUMENO : A_NO, i * 2 + 1); v->centro = 1;
        }
        v = voce(572, 64, 212, 268, AMBRA, SOPRA, L"Anteprima", 28, A_NO, 0); v->centro = 1;
        v = voce(104, 348, 680, 112, cTasto(), cTesto(), L"Fatto", 28, A_COLORE, 0); v->centro = 1;
        break;
    case V_IMP: {
        static const WCHAR *const g[] = { L"Schermo", L"App", L"Collegamenti", L"Avanzate" };
        for (i = 0; i < 4; i++) voce(104, 64 + i * 102, 192, 94, i == gruppo ? AMBRA : cTasto(), i == gruppo ? SOPRA : cTesto(), g[i], 24, A_GRUPPO, i);
        if (gruppo == 0) {
            riga(0, L"Tema", giorno ? L"Giorno" : L"Notte", A_TEMA, 0);
            riga(1, L"Tasto Home", nomeAngolo[angolo], A_LATO, 0);
            riga(2, L"Impostazioni Renault", L"Apri", A_IMPREN, 0);
            riga(3, L"Grafica delle pagine", vecchia ? L"Renault" : L"Nuova", A_GRAFICA, 0);
            riga(4, L"Colore", nomeTinta(), A_COLORE, 0); voci[nvoci - 1].bg = AMBRA; voci[nvoci - 1].fg = SOPRA;
        } else if (gruppo == 1) {
            riga(0, L"App nella Home", L"Gestisci", A_GESTISCI, 0);
            riga(1, L"Desktop Windows CE", L"Apri", A_DESKTOP, 0);
            for (i = 0; i < napp && !uguali(app[i], ESPLORA); i++) ;
            if (i < napp || napp < MAXAPP) riga(2, L"Desktop nella Home", i < napp ? L"Sì" : L"No", A_DESKHOME, 0);
            if (napp < MAXAPP) riga(3, L"Nuova app", L"Aggiungi", A_AGGIUNGI, 0);
        } else if (gruppo == 2) {
            for (i = 0; i < NSEZ; i++) {
                if (legame[i][0] == L'\\') titolo(t, legame[i]); else copia(t, legame[i][0] ? L"Finestra" : i == S_AA ? L"Collega" : L"Renault", 80);
                riga(i, nomeSez[i], t, A_COLLEGA, i);
            }
        } else {
            riga(0, L"Informazioni", L"Apri", A_INFO, 0);
            riga(1, L"Processi e finestre", L"Salva rapporto", A_RAPPORTO, 0);
            riga(2, L"Chiusura se inattiva", mai ? L"Mai" : L"10 minuti", A_CHIUSURA, 0);
            riga(3, L"Collegamenti", L"Azzera", A_AZZERA, 0);
            riga(4, L"Interfaccia originale", L"Esci", A_ESCI, 0);
        }
        break; }
    case V_AUDIO: {
        static const WCHAR *const n[] = { L"Radio", L"Media", L"Cambia sorgente", L"Interfaccia Renault" };
        static const WCHAR *const q[] = { L"DAB, FM, AM", L"USB, Bluetooth, AUX", L"Passa alla successiva", L"Senza cambiare pagina" };
        static const int k[] = { T_RADIO, T_MEDIA, T_SORGENTE, -1 };
        for (i = 0; i < 4; i++) { v = voce(104 + i % 2 * 344, 64 + i / 2 * 204, 336, 196, i ? cTasto() : AMBRA, i ? cTesto() : SOPRA, n[i], 34, A_TASTO, k[i]); sotto(v, q[i], i ? cGrigio() : SOPRA); }
        break; }
    case V_COLLEGA:
        v = voce(104, 56, 140, 72, cTasto(), cTesto(), L"Annulla", 24, A_IMP, 0); v->centro = 1;
        v = voce(252, 56, 160, 72, cTasto(), cTesto(), L"Programma", 24, A_PROGRAMMA, 0); v->centro = 1;
        if (legame[sezione][0]) { v = voce(420, 56, 140, 72, cTasto(), cTesto(), L"Scollega", 24, A_SCOLLEGA, 0); v->centro = 1; }
        if (nfin > 6) {
            copia(t, L"Pag. ", 80); numero(t, (u32)pagFin + 1, 1, 80); unisci(t, L" di ", 80); numero(t, (u32)(nfin + 5) / 6, 1, 80);
            v = voce(620, 56, 164, 72, cTasto(), cTesto(), t, 24, A_PAGFIN, 0); v->centro = 1;
        }
        for (i = pagFin * 6; i < nfin && i < pagFin * 6 + 6; i++) {
            v = voce(104 + i % 6 % 2 * 344, 140 + i % 6 / 2 * 110, 336, 103, cTasto(), cTesto(), fin[i].tit[0] ? fin[i].tit : fin[i].classe, 26, A_FINESTRA, i);
            sotto(v, fin[i].exe, cGrigio());
        }
        if (!nfin) {
            voce(108, 160, 676, 50, NESSUNO, cTesto(), L"Nessuna altra finestra visibile", 30, A_NO, 0);
            voce(108, 212, 676, 40, NESSUNO, cGrigio(), L"Tocca Programma per scegliere un file .exe", 22, A_NO, 0);
        }
        break;
    case V_MSG:
        voce(108, 90, 676, 60, NESSUNO, cTesto(), msg1, 40, A_NO, 0);
        voce(108, 160, 676, 60, NESSUNO, cGrigio(), msg2, 22, A_NO, 0);
        v = voce(104, 360, 680, 104, AMBRA, SOPRA, L"Va bene", 28, A_CONFERMA, 1); v->centro = 1;
        break;
    }
}

/* ---- disegno ---- */
static void riempi(HANDLE dc, const RECT *r, u32 c) { HANDLE b = CreateSolidBrush(c); FillRect(dc, r, b); DeleteObject(b); }
static void scrivi(HANDLE dc, const WCHAR *s, RECT r, int size, int peso, u32 c, u32 come) {
    LOGFONTW f; HANDLE h, old;
    if (!s[0]) return;
    memset(&f, 0, sizeof f); f.lfHeight = -size; f.lfWeight = peso; f.lfCharSet = 1; f.lfQuality = 4;
    h = CreateFontIndirectW(&f); old = SelectObject(dc, h);
    SetTextColor(dc, c); SetBkMode(dc, TRANSPARENT); DrawTextW(dc, s, -1, &r, come | DT_SINGLELINE | DT_VCENTER | 0x800 /* DT_NOPREFIX */);
    SelectObject(dc, old); DeleteObject(h);
}
static void icona(HANDLE dc, const Icona *k, int x, int y, u32 fg, u32 bg) {
    BITMAPINFO565 bi; u16 *px = NULL; HANDLE m, b, old; int i, n = k->lato * k->lato;
    memset(&bi, 0, sizeof bi); bi.biSize = 40; bi.biWidth = k->lato; bi.biHeight = -k->lato; bi.biPlanes = 1; bi.biBitCount = 16;
    bi.biCompression = BI_BITFIELDS; bi.mask[0] = 0xF800; bi.mask[1] = 0x07E0; bi.mask[2] = 0x001F;
    m = CreateCompatibleDC(dc); if (!m) return;
    b = CreateDIBSection(dc, &bi, 0, (void **)&px, NULL, 0);
    if (b && px) {
        for (i = 0; i < n; i++) {
            u32 a = i & 1 ? k->a[i >> 1] & 15u : k->a[i >> 1] >> 4, z = 15 - a;
            u32 r = ((fg & 255) * a + (bg & 255) * z) / 15, g = ((fg >> 8 & 255) * a + (bg >> 8 & 255) * z) / 15, l = ((fg >> 16 & 255) * a + (bg >> 16 & 255) * z) / 15;
            px[i] = (u16)((r >> 3) << 11 | (g >> 2) << 5 | l >> 3);
        }
        old = SelectObject(m, b); BitBlt(dc, x, y, k->lato, k->lato, m, 0, 0, SRCCOPY); SelectObject(m, old);
    }
    if (b) DeleteObject(b);
    DeleteDC(m);
}
static void disegna(HANDLE dc) {
    RECT tutto = { 0, 0, W, H }, r; int i, w, h; u32 bg, fg, fg2;
    riempi(dc, &tutto, cFondo());
    for (i = 0; i < nvoci; i++) {
        VOCE *v = &voci[i]; w = v->r.right - v->r.left; h = v->r.bottom - v->r.top;
        bg = v->bg; fg = v->fg; fg2 = v->fg2;
        if (i == giu) { bg = cTesto(); fg = fg2 = cFondo(); }
        if (bg != NESSUNO) riempi(dc, &v->r, bg);
        r = v->r;
        if (v->ico) {
            int s = v->ico->lato, y = v->a[0] ? r.top + 17 : r.top + (h - s) / 2;
            icona(dc, v->ico, r.left + (w - s) / 2, y, fg, bg);
            r.top += 58; r.bottom = r.top + 24;
        } else if (!v->centro && bg != NESSUNO) { r.left += 14; r.right -= 6; }
        if (v->b[0]) {
            RECT q = r; r.top += h / 2 - v->sa - 4; r.bottom = r.top + v->sa + 10; q.top = r.bottom - 2; q.bottom = q.top + v->sb + 8;
            scrivi(dc, v->b, q, v->sb, 400, fg2, v->centro ? DT_CENTER : 0);
        }
        scrivi(dc, v->a, r, v->sa, v->sa >= 24 || v->ico ? 700 : 400, fg, v->centro ? DT_CENTER : 0);
    }
}

/* prima in memoria, poi sullo schermo in un colpo solo: niente sfarfallio */
static void dipingi(HANDLE dc) {
    static HANDLE m, b; static u16 *px; BITMAPINFO565 bi;
    if (!m) {
        memset(&bi, 0, sizeof bi); bi.biSize = 40; bi.biWidth = W; bi.biHeight = -H; bi.biPlanes = 1; bi.biBitCount = 16;
        bi.biCompression = BI_BITFIELDS; bi.mask[0] = 0xF800; bi.mask[1] = 0x07E0; bi.mask[2] = 0x001F;
        m = CreateCompatibleDC(dc); b = m ? CreateDIBSection(dc, &bi, 0, (void **)&px, NULL, 0) : NULL; if (b) SelectObject(m, b);
    }
    if (!b) { disegna(dc); return; }
    disegna(m); BitBlt(dc, 0, 0, W, H, m, 0, 0, SRCCOPY);
}

/* ---- tocchi ---- */
static int colpita(int x, int y) {
    int i;
    for (i = nvoci - 1; i >= 0; i--) if (voci[i].act != A_NO && x >= voci[i].r.left && x < voci[i].r.right && y >= voci[i].r.top && y < voci[i].r.bottom) return i;
    return -1;
}
static int finito, pronto = 1;       /* pronto = 0: tastino grigio, si aspetta Renault */
static HINSTANCE istanza;
static void nonSalvato(void) { messaggio(L"Modifica non salvata", L"Controlla che la chiavetta non sia protetta.", V_IMP); }
/* ricreato quando cambia lato. 0x08000000: non ruba la tastiera all'app aperta */
static int creaTasto(void) {
    if (tasto) DestroyWindow(tasto);
    tasto = CreateWindowExW(WS_EX_TOPMOST | 0x08000000u, L"HomeProvaTasto", L"", WS_POPUP, ang() == 1 || ang() == 2 ? W - 72 : 0, ang() < 2 ? H - 56 : 0, 72, 56, NULL, NULL, istanza, NULL);
    return tasto != NULL;
}
static void agisci(int act, int arg) {
    int i;
    switch (act) {
    case A_HOME: vista = V_HOME; modifica = 0; sezione = -1; break;
    case A_APP: vista = V_APP; modifica = 0; sezione = -1; break;
    case A_INFO: vista = V_INFO; modifica = 0; break;
    case A_IMP: vista = V_IMP; modifica = 0; sezione = -1; break;
    case A_GRUPPO: gruppo = arg; break;
    case A_GESTISCI: vista = V_APP; modifica = napp > 0; break;
    case A_TEMA: giorno = !giorno; if (!salva()) nonSalvato(); break;
    case A_IMPREN: if (renault()) { vista = V_HOME; vai(P_IMP, 0, 0, L"Impostazioni"); } else spenta(); break;
    case A_DESKTOP: desktop(); break;
    case A_DESKHOME:
        for (i = 0; i < napp && !uguali(app[i], ESPLORA); i++) ;
        if (i < napp) { for (; i < napp - 1; i++) copia(app[i], app[i + 1], MAX_PATH); napp--; }
        else if (napp < MAXAPP) { for (i = napp++; i > 0; i--) copia(app[i], app[i - 1], MAX_PATH); copia(app[0], ESPLORA, MAX_PATH); }     /* al primo posto: la Home ne mostra tre */
        if (!salva()) nonSalvato();
        break;
    case A_COLORE: vista = V_COLORE; break;
    case A_MISURA: vista = V_MISURA; break;
    case A_TINTA: evidenza = tinte[arg].c; if (!salva()) nonSalvato(); break;
    case A_PIUMENO: { int k = arg / 2 * 8, q = (int)(evidenza >> k & 255) + (arg & 1 ? 17 : -17); q = q < 0 ? 0 : q > 255 ? 255 : q; evidenza = (evidenza & ~(255u << k)) | (u32)q << k; daSalvare = 1; break; }
    case A_GRAFICA: vecchia = !vecchia; if (!salva()) nonSalvato(); break;
    case A_CTL: premiCtl(arg); break;
    case A_LATO: angolo = (angolo + 1) % 4; creaTasto(); if (!salva()) nonSalvato(); break;
    case A_CHIUSURA: mai = !mai; if (!salva()) nonSalvato(); break;
    case A_AZZERA:
        for (i = 0; i < NSEZ; i++) legame[i][0] = 0;
        if (salva()) messaggio(L"Collegamenti azzerati", L"Le app nella Home sono rimaste.", V_IMP); else nonSalvato();
        break;
    case A_SEZIONE: modifica = 0; sezione = -1; if (vista == V_MSG || vista == V_COLLEGA || vista == V_SFOGLIA || vista == V_CONFERMA) vista = V_HOME; apriSezione(arg); break;
    case A_COLLEGA: apriCollega(arg); break;
    case A_TASTO: vista = V_HOME; if (arg >= 0) premi(arg); else if (renault()) lasciaSchermo(); else spenta(); break;
    case A_PAGFIN: pagFin = (pagFin + 1) % ((nfin + 5) / 6); break;
    case A_FINESTRA:
        if (arg >= nfin || sezione < 0) break;
        legaFinestra(legame[sezione], &fin[arg]); sezione = -1; vista = V_IMP; gruppo = 2; if (!salva()) nonSalvato();
        break;
    case A_SCOLLEGA: if (sezione >= 0) legame[sezione][0] = 0; sezione = -1; vista = V_IMP; gruppo = 2; if (!salva()) nonSalvato(); break;
    case A_ESCI: finito = 1; break;
    case A_MODIFICA: modifica = !modifica; break;
    case A_AGGIUNGI: sezione = -1; /* fallthrough */
    case A_PROGRAMMA: radice(dir, cartella); leggiDir(); vista = V_SFOGLIA; break;
    case A_AVVIA:
        if (arg >= napp) break;
        if (vista == V_APP && modifica) {
            for (i = arg; i < napp - 1; i++) copia(app[i], app[i + 1], MAX_PATH);
            if (!--napp) modifica = 0;
            if (!salva()) messaggio(L"Modifica non salvata", L"Controlla che la chiavetta non sia protetta.", V_APP);
        } else avvia(app[arg]);
        break;
    case A_SU:
        if (arg) { vista = V_SFOGLIA; break; }
        i = lung(dir) - 1; if (i > 0) { i--; while (i > 0 && dir[i] != L'\\') i--; dir[i + 1] = 0; }
        leggiDir(); break;
    case A_PAGINA: pagina = (pagina + 1) % ((nfile + 5) / 6); break;
    case A_FILE: scegliFile(arg); break;
    case A_CONFERMA: if (arg) vista = dopoMsg; else aggiungi(); break;
    case A_RAPPORTO: rapporto(); break;
    }
    if (daSalvare && vista != V_MISURA) { daSalvare = 0; if (!salva()) nonSalvato(); }      /* una scrittura sola, a scelta finita */
}
static i32 proc(HWND h, u32 m, u32 wp, i32 lp) {
    int x = (i16)(lp & 0xffff), y = (i16)((u32)lp >> 16), i;
    switch (m) {
    case WM_ERASEBKGND: return 1;
    case WM_CLOSE: finito = 1; return 0;
    case WM_PAINT: { PAINTSTRUCT ps; HANDLE dc = BeginPaint(h, &ps); if (giu < 0) disponi(); dipingi(dc); EndPaint(h, &ps); return 0; }
    case WM_LBUTTONDOWN:
        tocchi++; ultimoTocco = GetTickCount(); giu = colpita(x, y);
        if (giu >= 0) InvalidateRect(h, &voci[giu].r, FALSE);
        return 0;
    case WM_LBUTTONUP:
        i = giu; giu = -1;
        if (i >= 0 && i == colpita(x, y)) agisci(voci[i].act, voci[i].arg);
        if (!fuori) InvalidateRect(h, NULL, FALSE);
        return 0;
    }
    return DefWindowProcW(h, m, wp, lp);
}
/* il tastino sempre in primo piano mentre è aperta un'altra app */
static i32 procTasto(HWND h, u32 m, u32 wp, i32 lp) {
    switch (m) {
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: { PAINTSTRUCT ps; RECT r = { 0, 0, 72, 56 }; HANDLE dc = BeginPaint(h, &ps); u32 c = pronto ? AMBRA : RGB(195, 203, 197); riempi(dc, &r, c); icona(dc, &icoHome, 18, 10, SOPRA, c); EndPaint(h, &ps); return 0; }
    case WM_LBUTTONUP: if (pronto) torna(); return 0;
    }
    return DefWindowProcW(h, m, wp, lp);
}

static void collega(void) {
    HMODULE c = LoadLibraryW(L"coredll.dll"), t = LoadLibraryW(L"toolhelp.dll");
#define PRENDI(v, lib, nome) *(void **)&v = lib ? GetProcAddressW(lib, nome) : NULL
    PRENDI(pGetLocalTime, c, L"GetLocalTime"); PRENDI(pEnumWindows, c, L"EnumWindows");
    PRENDI(pGetWindowThreadProcessId, c, L"GetWindowThreadProcessId"); PRENDI(pIsWindowVisible, c, L"IsWindowVisible"); PRENDI(pFindWindowW, c, L"FindWindowW"); PRENDI(pPostMessageW, c, L"PostMessageW"); PRENDI(pSetWindowPos, c, L"SetWindowPos"); PRENDI(pWindowFromPoint, c, L"WindowFromPoint");
    PRENDI(pRegisterWindowMessageW, c, L"RegisterWindowMessageW"); PRENDI(pOpenProcess, c, L"OpenProcess");
    PRENDI(pReadProcessMemory, c, L"ReadProcessMemory"); PRENDI(pRegQueryValueExW, c, L"RegQueryValueExW");
    PRENDI(pGetWindowTextW, c, L"GetWindowTextW"); PRENDI(pGetClassNameW, c, L"GetClassNameW");
    PRENDI(pSnapshot, t, L"CreateToolhelp32Snapshot"); PRENDI(pFirst, t, L"Process32First");
    PRENDI(pNext, t, L"Process32Next"); PRENDI(pCloseSnapshot, t, L"CloseToolhelp32Snapshot");
}
/* resta sopra alle pagine che AppMain apre dopo di noi. 0x13: non sposta, non ridimensiona, non attiva */
static void inCima(void) { if (pSetWindowPos && !retromarcia()) pSetWindowPos(tasto, (HWND)-1, 0, 0, 0, 0, 0x13); }
/* Avvio da chiavetta: ULC_launcher.exe esegue \\MD\\ULC2_recovery.exe quando compare la chiavetta. Il tastino appare subito, grigio;
 * diventa arancione quando Renault è pronta, o comunque dopo un minuto. */
static void attendiRenault(void) {
    u32 t0 = GetTickCount(), da = 0, g = 0; int c = 0, a = 0, x; MSG m;
    ShowWindow(tasto, 4);
    while (GetTickCount() - t0 < 60000 || c) {
        while (PeekMessageW(&m, NULL, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); }    /* mai bloccare chi ci scrive */
        x = retromarcia(); if (x != c) { c = x; ShowWindow(tasto, c ? SW_HIDE : 4); diario(L"retrocamera ", c ? L"visibile" : L"nascosta"); }
        x = renault(); if (x != a) { a = x; da = GetTickCount(); diario(L"AppMain ", a ? L"trovato" : L"sparito"); }
        if (a && !c && GetTickCount() - da >= 20000) return;
        if (!c && ++g % 5 == 0) inCima();
        Sleep(200);
    }
    diario(L"un minuto passato, continuo lo stesso", L"");
}
int entry(HINSTANCE inst, HINSTANCE prev, LPWSTR cmd, int show) {
    WNDCLASSW wc; MSG m; DWORD fine; ORA o; int i, giro = 0;
    GetModuleFileNameW(NULL, cartella, MAX_PATH);
    copia(mioNome, file(cartella), MAX_PATH);
    i = (int)(file(cartella) - cartella); cartella[i] = 0;
    collega();
    if (pFindWindowW && (pFindWindowW(L"HomeProva", NULL) || pFindWindowW(L"HomeProvaTasto", NULL))) TerminateProcess(CE_CURPROC, 0);
    automatico = uguali(mioNome, L"ULC2_recovery.exe");
    carica();
    W = GetSystemMetrics(SM_CXSCREEN); H = GetSystemMetrics(SM_CYSCREEN);
    memset(&wc, 0, sizeof wc);
    wc.lpfnWndProc = procTasto; wc.hInstance = inst; wc.lpszClassName = L"HomeProvaTasto"; RegisterClassW(&wc);
    wc.lpfnWndProc = proc; wc.lpszClassName = L"HomeProva"; RegisterClassW(&wc);
    istanza = inst; pronto = !automatico; creaTasto();          /* prima dell'attesa: segnala alla seconda copia che ci siamo */
    if (automatico) {
        diaT0 = GetTickCount(); diaF = nuovoFile(L"homeprova_diario.txt");
        diario(L"avviato: ", cartella); diario(L"finestra del tastino: ", tasto ? L"creata" : L"NON creata");
        diario(L"funzioni mancanti: ", !pFindWindowW ? L"FindWindowW" : !pIsWindowVisible ? L"IsWindowVisible" : !pSetWindowPos ? L"SetWindowPos" : !pSnapshot ? L"processi" : L"nessuna");
        attendiRenault();
    }
    /* la Home non è "sempre in primo piano": non deve coprire apposta la retrocamera */
    wnd = CreateWindowExW(0, L"HomeProva", L"Home di prova", automatico ? WS_POPUP : WS_POPUP | WS_VISIBLE, 0, 0, W, H, NULL, NULL, inst, NULL);
    if (!wnd || !tasto) TerminateProcess(CE_CURPROC, 1);
    if (automatico) {
        pronto = 1; camera = retromarcia(); lasciaSchermo(); inCima(); InvalidateRect(tasto, NULL, FALSE);
        diario(L"tastino arancione, ", stessaVersione() ? L"AppMain 9.1.3" : L"AppMain di un'altra versione");
        if (diaF != INVALID_HANDLE_VALUE) { rapF = diaF; elenchi(); scriviRiga(diaF, L""); FlushFileBuffers(diaF); }     /* resta aperto: seguono i comandi */
    } else { SetForegroundWindow(wnd); UpdateWindow(wnd); }
    CeSetThreadPriority((HANDLE)65 /* questo thread */, 249);   /* il normale e' 251: con Android Auto a pieno carico il tasto deve rispondere */
    ultimoTocco = GetTickCount();
    while (!finito) {
        while (PeekMessageW(&m, NULL, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); }
        continua();
        if (giro % 15 == 0) seguiPagina();
        if (giro % 50 == 0 && fuori && !camera) inCima();
        if (giro % 10 == 3) sorveglia();
        if (++giro % 2 == 0 && retromarcia() != camera) {       /* venticinque volte al secondo */
            camera = !camera;
            if (camera) { ShowWindow(tasto, SW_HIDE); /* prima di tutto */ ShowWindow(wnd, SW_HIDE); }
            else if (fuori) ShowWindow(tasto, 4); else torna();
        }
        if (processo && GetExitCodeProcess(processo, &fine) && fine != 259) { CloseHandle(processo); processo = NULL; chiusa = GetTickCount() | 1; }
        if (chiusa && giro % 10 == 5) {                         /* finita davvero, o ha solo avviato una copia di se' (Android Auto)? */
            DWORD p = cercaPid(nomeProc); if (!p) p = pidDi(estranea());
            if (!fuori) chiusa = 0;
            else if (p && pOpenProcess && (processo = pOpenProcess(0, FALSE, p)) != NULL) { chiusa = 0; diario(L"l'app continua in un altro processo: ", nomeProc); }
            else if (!p && (i32)(GetTickCount() - chiusa) > 2000) { chiusa = 0; torna(); }
        }
        if (!fuori) {
            if (!mai && !camera && vista != V_PAGINA && GetTickCount() - ultimoTocco > FERMO_MS) { if (automatico) lasciaSchermo(); else finito = 1; }
            if (pGetLocalTime && giu < 0) { pGetLocalTime(&o); if (o.minuto != minutoVisto) { minutoVisto = o.minuto; InvalidateRect(wnd, NULL, FALSE); } }
        }
        Sleep(20);
    }
    if (diaF != INVALID_HANDLE_VALUE) CloseHandle(diaF);
    DestroyWindow(tasto); DestroyWindow(wnd);
    TerminateProcess(CE_CURPROC, 0);
    return 0;
}
