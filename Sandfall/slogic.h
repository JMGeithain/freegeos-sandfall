/***********************************************************************
 *
 *  PROJEKT:   Sandfall 1.0 fuer FreeGEOS
 *  DATEI:     slogic.h  -  Spiellogik (reines C, ohne GEOS-Aufrufe)
 *
 *  Wird von sandfall.goc eingebunden und vom Pruefstand (test/) mit
 *  gcc uebersetzt. Die Regeln sind dieselben wie in Sandfall 1.0 fuer
 *  GeoWorks 1 (app/sandfall.nasm im Repo geoworks-1-sandfall):
 *
 *  * Rechts liegen drei Formen aus Sand (Bloecke aus BS x BS Koernern,
 *    jede Form in einer Farbe). Man waehlt eine, schiebt sie ueber das
 *    Feld und laesst sie fallen.
 *  * Jedes Korn faellt gerade nach unten; ist darunter besetzt, rutscht
 *    es schraeg nach unten links oder rechts (SandStep). So entstehen
 *    Sandberge.
 *  * Reicht eine Farbe ohne Unterbrechung von der linken bis zur
 *    rechten Wand (Koerner beruehren sich, auch schraeg ueber Eck),
 *    verschwindet der ganze zusammenhaengende Sand dieser Farbe
 *    (FindClears). Der Sand darueber rutscht nach - eine Kette.
 *  * Bleibt nach einem Wurf Sand ueber der roten Linie, ist das Spiel
 *    vorbei.
 *
 *  Punkte: 6 je Block einer Form, 1 je verschwundenem Korn mal der
 *  Runde der Kette. Die Stufe (und damit die Zahl der Farben) richtet
 *  sich nach den Punkten.
 *
 *  Der Ablauf eines Wurfs (Fallen, Blinken, Kette) steht in
 *  sandfall.goc, weil er an Timer und Bildschirm haengt; hier stehen
 *  nur die einzelnen Schritte.
 *
 *  SPDX-License-Identifier: Apache-2.0
 *  2026 (c) Johannes Moeller, Syhra
 *
 ***********************************************************************/

/* ---------- Groessen ---------- */

#define GW          60          /* Feld: Koerner waagerecht (10 Bloecke) */
#define GH          80          /* Koerner senkrecht */
#define BS          6           /* Koerner je Blockkante */
#define RL          20          /* erste Zeile unter der roten Linie */
#define NCELL       (GW * GH)
#define NSHAPE      16          /* Zahl der Formen */
#define NSLOT       3           /* Plaetze in der Ablage rechts */
#define MAXBLK      5           /* hoechstens 5 Bloecke je Form */
#define MAXSTEP     600         /* Sicherheitsgrenze fuer ein Fallen */
#define NO_SEL      0xFF        /* keine Form gewaehlt */

/* ---------- Inhalt einer Zelle ----------
 * Bit 0-2: Farbe 1..6 (0 = leer, 7 = weiss beim Blinken)
 * Bit 3:   dunkles Korn (feine Schattierung, nur in Echtfarben sichtbar)
 * Bit 5:   wird gleich abgeraeumt (FindClears)
 * Bit 6:   schon besucht (nur waehrend FindClears) */
#define C_COLOR     0x07
#define C_DARK      0x08
#define C_MARK      0x20
#define C_SEEN      0x40
#define C_FLASH     7

/* ---------- Formen ----------
 * Zahl der Bloecke, Breite und Hoehe in Bloecken, dann Spalte/Zeile
 * jedes Blocks. Dieselben 16 Formen wie in der GeoWorks-1-Fassung. */
typedef struct {
    byte n, w, h;
    byte b[MAXBLK][2];
} Shape;

static const Shape shapes[NSHAPE] = {
    { 3, 1, 3, { {0,0}, {0,1}, {0,2} } },               /* I3 stehend */
    { 3, 3, 1, { {0,0}, {1,0}, {2,0} } },               /* I3 liegend */
    { 4, 4, 1, { {0,0}, {1,0}, {2,0}, {3,0} } },        /* I4 liegend */
    { 4, 2, 2, { {0,0}, {1,0}, {0,1}, {1,1} } },        /* O */
    { 4, 3, 2, { {0,0}, {1,0}, {2,0}, {1,1} } },        /* T */
    { 4, 3, 2, { {1,0}, {0,1}, {1,1}, {2,1} } },        /* T kopfueber */
    { 4, 3, 2, { {1,0}, {2,0}, {0,1}, {1,1} } },        /* S */
    { 4, 3, 2, { {0,0}, {1,0}, {1,1}, {2,1} } },        /* Z */
    { 4, 2, 3, { {0,0}, {0,1}, {0,2}, {1,2} } },        /* L */
    { 4, 2, 3, { {1,0}, {1,1}, {1,2}, {0,2} } },        /* J */
    { 3, 2, 2, { {0,0}, {0,1}, {1,1} } },               /* kleines L */
    { 3, 2, 2, { {1,0}, {0,1}, {1,1} } },               /* kleines J */
    { 5, 3, 3, { {0,0}, {0,1}, {0,2}, {1,2}, {2,2} } }, /* grosse Ecke */
    { 5, 3, 3, { {0,0}, {1,0}, {2,0}, {2,1}, {2,2} } }, /* grosse Ecke 2 */
    { 2, 1, 2, { {0,0}, {0,1} } },                      /* zwei stehend */
    { 2, 2, 1, { {0,0}, {1,0} } },                      /* zwei liegend */
};

/* Dunkle Koerner in einem Block (BS x BS), etwa jedes sechste. Der
 * Eintrag wird je Block um 7 verschoben, damit nicht alle Bloecke
 * gleich aussehen (siehe GrainValue). */
static const byte speckle[BS * BS] = {
    0,0,1,0,0,0,
    0,0,0,0,0,1,
    1,0,0,0,0,0,
    0,0,0,1,0,0,
    0,1,0,0,0,0,
    0,0,0,0,1,0
};

/* Stufe 2 ab 10 000 Punkten, 3 ab 30 000 usw.; je Stufe eine Farbe
 * mehr (4 bis 6 Farben). */
#define NSTUFEN     5
static const dword stufen[NSTUFEN] = { 10000, 30000, 60000, 100000, 150000 };

/* ---------- Zustand ---------- */

static byte    gGrid[GH][GW];       /* liegender Sand */
static byte    gOvl[RL][GW];        /* gewaehlte Form ueber der roten Linie */
static word    gQueue[NCELL];       /* Warteschlange fuer FindClears */

static byte    tShape[NSLOT];       /* Form je Ablageplatz */
static byte    tColor[NSLOT];       /* Farbe 1..6 je Ablageplatz */
static byte    tUsed[NSLOT];        /* Platz schon geworfen */
static byte    gSel = NO_SEL;       /* gewaehlter Platz oder NO_SEL */
static sword   gPcol;               /* linke Kornspalte der Form */

static dword   gScore;              /* Punkte */
static dword   gBest;               /* Rekord */
static dword   gGain;               /* Punkte des letzten Wurfs (Anzeige) */
static word    gStufe = 1;          /* Stufe 1.. */
static byte    gNcol = 4;           /* Farben in dieser Stufe */
static byte    gOver;               /* Spiel vorbei */
static word    gChain;              /* Runde der Kette (1, 2, ...) */

static word    gRand = 1;           /* Zufallszahl (vom Aufrufer gesetzt) */
static word    gTick;               /* zaehlt SandStep, wechselt Richtungen */

/* ---------- Hilfen ---------- */

/* Wuerfel: 16-Bit-Kongruenzgenerator wie in der GeoWorks-1-Fassung,
 * benutzt wird das obere Byte. Rueckgabe 0..n-1. */
static byte
RandMod(byte n)
{
    gRand = (word) (gRand * 25173u + 13849u);
    return (byte) ((gRand >> 8) % n);
}

/* Punkte zu Spielstand und Wurf-Anzeige dazuzaehlen. */
static void
AddGain(dword p)
{
    gScore += p;
    gGain += p;
}

/* Stufe und Farbzahl aus den Punkten bestimmen. */
static void
CalcStufe(void)
{
    word s = 1;
    while (s <= NSTUFEN && gScore >= stufen[s - 1]) s++;
    gStufe = s;
    gNcol = (byte) ((s + 3 > 6) ? 6 : s + 3);
}

/* Die gewaehlte Form (oder 0, wenn keine). */
static const Shape *
SelShape(void)
{
    return (gSel == NO_SEL) ? 0 : &shapes[tShape[gSel]];
}

/* Wert eines Korns der Form: Farbe col, dunkel nach der Tabelle
 * speckle (Zeile r, Spalte c im Block blk). */
static byte
GrainValue(byte col, byte r, byte c, byte blk)
{
    word i = (word) ((r * BS + c + 7 * blk) % (BS * BS));
    return (byte) (speckle[i] ? (col | C_DARK) : col);
}

/* ---------- Ablage ---------- */

/* Drei neue Formen mit zufaelliger Form und Farbe. */
static void
NewTray(void)
{
    byte i;
    CalcStufe();
    for (i = 0; i < NSLOT; i++) {
        tShape[i] = RandMod(NSHAPE);
        tColor[i] = (byte) (RandMod(gNcol) + 1);
        tUsed[i] = 0;
    }
}

/* Erster Platz, der noch eine Form hat, sonst NO_SEL. */
static byte
FirstFree(void)
{
    byte i;
    for (i = 0; i < NSLOT; i++) {
        if (!tUsed[i]) return i;
    }
    return NO_SEL;
}

/* Linke Kornspalte setzen und so begrenzen, dass die gewaehlte Form
 * ganz im Feld bleibt. */
static void
SetPcol(sword col)
{
    const Shape *s = SelShape();
    if (col < 0) col = 0;
    if (s && col > GW - s->w * BS) col = GW - s->w * BS;
    gPcol = col;
}

/* Form so legen, dass ihre Mitte unter der Kornspalte gcol liegt
 * (Maus). */
static void
CenterOn(sword gcol)
{
    const Shape *s = SelShape();
    if (!s) return;
    SetPcol(gcol - (s->w * BS) / 2);
}

/* Die gewaehlte Form als Koerner in ein Feld stempeln, untere Zeile
 * RL-1, linke Spalte gPcol. rows ist das Ziel (gGrid oder gOvl), die
 * Zeilen werden ab 0 gezaehlt; beide sind GW breit. */
static void
StampPiece(byte (*rows)[GW])
{
    const Shape *s = SelShape();
    byte  k, r, c, col;
    sword top, x, y;

    if (!s) return;
    col = tColor[gSel];
    top = RL - s->h * BS;
    for (k = 0; k < s->n; k++) {
        x = gPcol + s->b[k][0] * BS;
        y = top + s->b[k][1] * BS;
        for (r = 0; r < BS; r++) {
            for (c = 0; c < BS; c++) {
                rows[y + r][x + c] = GrainValue(col, r, c, k);
            }
        }
    }
}

/* Die gewaehlte Form ueber der roten Linie (gOvl) neu aufbauen; leer,
 * wenn keine gewaehlt ist oder das Spiel vorbei ist. */
static void
BuildOvl(void)
{
    memset(gOvl, 0, sizeof(gOvl));
    if (gSel != NO_SEL && !gOver) StampPiece(gOvl);
}

/* Platz s waehlen, wenn er noch eine Form hat. Rueckgabe TRUE, wenn
 * sich die Wahl geaendert hat. */
static Boolean
ChooseSlot(byte s)
{
    if (gOver || s >= NSLOT || tUsed[s]) return FALSE;
    gSel = s;
    SetPcol(gPcol);             /* fuer die neue Breite im Feld halten */
    BuildOvl();
    return TRUE;
}

/* Pfeil hoch: die naechste Form der Ablage. */
static Boolean
NextSlot(void)
{
    byte i, s = gSel;
    if (gOver) return FALSE;
    for (i = 0; i < NSLOT; i++) {
        s = (byte) ((s == NO_SEL || s + 1 >= NSLOT) ? 0 : s + 1);
        if (!tUsed[s]) return ChooseSlot(s);
    }
    return FALSE;
}

/* ---------- Spiel ---------- */

/* Neues Spiel: Feld leer, Punkte 0, neue Ablage, erste Form gewaehlt
 * und mittig ueber dem Feld. */
static void
NewGame(void)
{
    memset(gGrid, 0, sizeof(gGrid));
    gScore = 0;
    gGain = 0;
    gOver = 0;
    NewTray();
    gSel = 0;
    SetPcol((GW - 3 * BS) / 2);
    BuildOvl();
}

/* Wurf beginnen: die gewaehlte Form faellt als Sand ins Feld. Gibt
 * FALSE zurueck, wenn nichts zu werfen ist. Danach laeuft SandStep,
 * bis nichts mehr rutscht, dann FindClears usw. (sandfall.goc). */
static Boolean
DropPiece(void)
{
    const Shape *s = SelShape();
    if (gOver || !s) return FALSE;
    gGain = 0;
    StampPiece(gGrid);
    tUsed[gSel] = 1;
    AddGain((dword) s->n * 6);          /* 6 Punkte je Block */
    gSel = NO_SEL;
    BuildOvl();
    gChain = 1;
    return TRUE;
}

/* Ein Schritt: jedes Korn faellt eine Zeile, wenn darunter frei ist,
 * sonst rutscht es schraeg nach unten links oder rechts (welche Seite
 * zuerst, wechselt mit Spalte und Schritt). Die Zeilen werden von
 * unten nach oben bearbeitet, damit ein Korn je Schritt nur einmal
 * zieht; die Laufrichtung jeder Zeile wechselt ebenfalls. Rueckgabe
 * TRUE, wenn sich etwas bewegt hat. */
static Boolean
SandStep(void)
{
    sword   y, x, dx, x0;
    word    i;
    byte    v;
    Boolean moved = FALSE, lfirst;

    gTick++;
    for (y = GH - 2; y >= 0; y--) {
        if ((y + gTick) & 1) {
            x0 = GW - 1;
            dx = -1;
        } else {
            x0 = 0;
            dx = 1;
        }
        for (i = 0, x = x0; i < GW; i++, x += dx) {
            v = gGrid[y][x];
            if (!v) continue;
            if (!gGrid[y + 1][x]) {             /* gerade nach unten */
                gGrid[y + 1][x] = v;
                gGrid[y][x] = 0;
                moved = TRUE;
                continue;
            }
            lfirst = ((x + gTick) & 1) != 0;    /* schraeg: Seite wechselt */
            if (lfirst && x > 0 && !gGrid[y + 1][x - 1]) {
                gGrid[y + 1][x - 1] = v;
                gGrid[y][x] = 0;
                moved = TRUE;
            } else if (x < GW - 1 && !gGrid[y + 1][x + 1]) {
                gGrid[y + 1][x + 1] = v;
                gGrid[y][x] = 0;
                moved = TRUE;
            } else if (!lfirst && x > 0 && !gGrid[y + 1][x - 1]) {
                gGrid[y + 1][x - 1] = v;
                gGrid[y][x] = 0;
                moved = TRUE;
            }
        }
    }
    return moved;
}

/* Die 8 Nachbarn fuer FindClears (auch schraeg). */
static const sbyte nbdx[8] = { -1, 0, 1, -1, 1, -1, 0, 1 };
static const sbyte nbdy[8] = { -1, -1, -1, 0, 0, 1, 1, 1 };

/* Flecken einer Farbe, die von der linken bis zur rechten Wand
 * reichen, mit C_MARK kennzeichnen. Gesucht wird von jeder Zelle der
 * linken Wand aus mit einer Breitensuche ueber die 8 Nachbarn
 * gleicher Farbe (dunkel oder hell zaehlt gleich). Rueckgabe: Zahl
 * der markierten Koerner (0 = nichts abzuraeumen). */
static word
FindClears(void)
{
    word  total = 0, head, tail, p, q, k;
    sword y, r, c, nr, nc;
    byte  col, right;

    for (y = 0; y < GH; y++) {
        col = (byte) (gGrid[y][0] & C_COLOR);
        if (!col || (gGrid[y][0] & C_SEEN)) continue;
        /* Breitensuche ab der linken Wand */
        gGrid[y][0] |= C_SEEN;
        gQueue[0] = (word) (y * GW);
        head = 0;
        tail = 1;
        right = 0;
        while (head < tail) {
            p = gQueue[head++];
            r = (sword) (p / GW);
            c = (sword) (p % GW);
            if (c == GW - 1) right = 1;
            for (k = 0; k < 8; k++) {
                nr = r + nbdy[k];
                nc = c + nbdx[k];
                if (nr < 0 || nr >= GH || nc < 0 || nc >= GW) continue;
                if (gGrid[nr][nc] & C_SEEN) continue;
                if ((gGrid[nr][nc] & C_COLOR) != col) continue;
                gGrid[nr][nc] |= C_SEEN;
                gQueue[tail++] = (word) (nr * GW + nc);
            }
        }
        /* Fleck erreicht die rechte Wand: alle seine Koerner markieren */
        if (right) {
            total += tail;
            for (q = 0; q < tail; q++) {
                p = gQueue[q];
                gGrid[p / GW][p % GW] |= C_MARK;
            }
        }
    }
    /* Besucht-Kennzeichen wieder loeschen */
    for (p = 0; p < NCELL; p++) {
        ((byte *) gGrid)[p] &= (byte) ~C_SEEN;
    }
    return total;
}

/* Markierte Koerner entfernen (nach dem Blinken). */
static void
RemoveMarked(void)
{
    word p;
    for (p = 0; p < NCELL; p++) {
        if (((byte *) gGrid)[p] & C_MARK) ((byte *) gGrid)[p] = 0;
    }
}

/* Liegt Sand ueber der roten Linie? */
static Boolean
AboveLine(void)
{
    word p;
    for (p = 0; p < RL * GW; p++) {
        if (((byte *) gGrid)[p]) return TRUE;
    }
    return FALSE;
}

/* Wurf abschliessen, wenn nichts mehr rutscht und nichts mehr
 * abzuraeumen ist: Spielende pruefen, Stufe neu, Rekord und die
 * naechste Form waehlen (nach drei Wuerfen eine neue Ablage).
 * Rueckgabe TRUE, wenn ein neuer Rekord erreicht wurde. */
static Boolean
FinishDrop(void)
{
    Boolean rec = FALSE;
    byte    s;

    if (AboveLine()) gOver = 1;
    CalcStufe();
    if (gScore > gBest) {
        gBest = gScore;
        rec = TRUE;
    }
    if (!gOver) {
        s = FirstFree();
        if (s == NO_SEL) {
            NewTray();
            s = 0;
        }
        gSel = s;
        SetPcol(gPcol);
    }
    BuildOvl();
    return rec;
}
