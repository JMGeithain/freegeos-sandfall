/***********************************************************************
 *  Pruefstand fuer die Spiellogik von Sandfall (slogic.h) mit gcc.
 *  1. SandStep verliert und erfindet keine Koerner, der Sand kommt zur
 *     Ruhe und liegt dann stabil (kein Korn kann noch fallen/rutschen).
 *  2. FindClears gegen eine einfache Vergleichsrechnung (Ausbreiten bis
 *     nichts mehr dazukommt) auf zufaelligen Feldern.
 *  3. Eine volle Zeile einer Farbe wird abgeraeumt.
 *  4. 300 ganze Spiele mit zufaelligen Wuerfen bis zum Spielende, mit
 *     derselben Reihenfolge wie sandfall.goc (Fallen, Abraeumen, Kette).
 ***********************************************************************/
#include "types.h"
#include "../Sandfall/slogic.h"

static int fails;
#define CHECK(c, ...) do { if (!(c)) { printf("FEHLER: " __VA_ARGS__); printf("\n"); fails++; } } while (0)

static void count(long *n) {
    int y, x; memset(n, 0, 16 * sizeof(long));
    for (y = 0; y < GH; y++) for (x = 0; x < GW; x++) n[gGrid[y][x] & 15]++;
}

static int settle(void) {
    int n = 0;
    while (SandStep()) { if (++n > 4 * MAXSTEP) return -1; }
    return n;
}

static int stable(void) {
    int y, x;
    for (y = 0; y < GH - 1; y++) for (x = 0; x < GW; x++) {
        if (!gGrid[y][x]) continue;
        if (!gGrid[y + 1][x]) return 0;
        if (x > 0 && !gGrid[y + 1][x - 1]) return 0;
        if (x < GW - 1 && !gGrid[y + 1][x + 1]) return 0;
    }
    return 1;
}

/* Vergleich: Etikett je Fleck durch wiederholtes Ausbreiten */
static int lab[GH][GW];
static word refClears(byte mark[GH][GW]) {
    int y, x, k, ch, n = 0, id = 0;
    memset(lab, 0, sizeof(lab));
    for (y = 0; y < GH; y++) for (x = 0; x < GW; x++) if (gGrid[y][x] & 7) lab[y][x] = ++id;
    do {
        ch = 0;
        for (y = 0; y < GH; y++) for (x = 0; x < GW; x++) {
            if (!lab[y][x]) continue;
            for (k = 0; k < 8; k++) {
                int ny = y + nbdy[k], nx = x + nbdx[k];
                if (ny < 0 || ny >= GH || nx < 0 || nx >= GW || !lab[ny][nx]) continue;
                if ((gGrid[ny][nx] & 7) != (gGrid[y][x] & 7)) continue;
                if (lab[ny][nx] < lab[y][x]) { lab[y][x] = lab[ny][nx]; ch = 1; }
            }
        }
    } while (ch);
    static char L[NCELL + 1], R[NCELL + 1];
    memset(L, 0, sizeof(L)); memset(R, 0, sizeof(R));
    for (y = 0; y < GH; y++) { if (lab[y][0]) L[lab[y][0]] = 1; if (lab[y][GW - 1]) R[lab[y][GW - 1]] = 1; }
    for (y = 0; y < GH; y++) for (x = 0; x < GW; x++) {
        mark[y][x] = lab[y][x] && L[lab[y][x]] && R[lab[y][x]];
        n += mark[y][x];
    }
    return (word) n;
}

int main(void) {
    long a[16], b[16];
    int t, y, x, games, drops = 0, clears = 0, maxChain = 0;
    static byte mark[GH][GW];
    dword maxScore = 0;

    srand(4711);
    /* 1 + 2: zufaellige Felder */
    for (t = 0; t < 200; t++) {
        memset(gGrid, 0, sizeof(gGrid));
        int dens = 20 + rand() % 60, nc = 1 + rand() % 6;
        for (y = 0; y < GH; y++) for (x = 0; x < GW; x++)
            if (rand() % 100 < dens) gGrid[y][x] = (byte) ((1 + rand() % nc) | ((rand() % 6) ? 0 : C_DARK));
        count(a);
        int n = settle();
        count(b);
        CHECK(n >= 0, "Sand kommt nicht zur Ruhe (Feld %d)", t);
        CHECK(!memcmp(a, b, sizeof(a)), "Koerner verloren/erfunden (Feld %d)", t);
        CHECK(stable(), "Sand liegt nicht stabil (Feld %d)", t);
        word r = refClears(mark), f = FindClears();
        CHECK(r == f, "FindClears %u statt %u (Feld %d)", f, r, t);
        for (y = 0; y < GH; y++) for (x = 0; x < GW; x++) {
            CHECK(!!(gGrid[y][x] & C_MARK) == mark[y][x], "Markierung falsch %d/%d (Feld %d)", x, y, t);
            CHECK(!(gGrid[y][x] & C_SEEN), "C_SEEN nicht geloescht");
        }
    }
    /* 3: volle untere Bloecke einer Farbe */
    memset(gGrid, 0, sizeof(gGrid));
    for (y = GH - BS; y < GH; y++) for (x = 0; x < GW; x++) gGrid[y][x] = 3;
    gGrid[GH - 1][5] = 2;          /* ein fremdes Korn unterbricht nicht */
    CHECK(FindClears() == GW * BS - 1, "volle Zeile nicht abgeraeumt");
    RemoveMarked();
    for (y = 0; y < GH; y++) for (x = 0; x < GW; x++) if (gGrid[y][x] && !(y == GH - 1 && x == 5)) CHECK(0, "Rest nach RemoveMarked");

    /* 4: ganze Spiele wie in sandfall.goc */
    for (games = 0; games < 300; games++) {
        gRand = (word) (rand() | 1);
        gBest = 0;
        NewGame();
        int guard = 0;
        while (!gOver && guard++ < 2000) {
            dword before = gScore;
            if (rand() % 3) ChooseSlot((byte) (rand() % NSLOT));
            if (rand() % 4 == 0) NextSlot();
            CenterOn((sword) (rand() % GW));
            const Shape *s = SelShape();
            CHECK(s != 0, "keine Form gewaehlt");
            CHECK(gPcol >= 0 && gPcol + s->w * BS <= GW, "Form ragt aus dem Feld");
            long sand0[16]; count(sand0);
            long g0 = 0; for (x = 1; x < 16; x++) g0 += sand0[x];
            CHECK(DropPiece(), "Wurf nicht moeglich");
            drops++;
            count(a); long g1 = 0; for (x = 1; x < 16; x++) g1 += a[x];
            CHECK(g1 == g0 + (long) s->n * BS * BS, "Wurf: falsche Kornzahl");
            for (;;) {
                int n = settle();
                CHECK(n >= 0 && n <= MAXSTEP * 2, "Fallen zu lang (%d)", n);
                word c = FindClears();
                if (!c) break;
                AddGain((dword) c * gChain);
                RemoveMarked();
                clears++;
                gChain++;
                if ((int) gChain - 1 > maxChain) maxChain = gChain - 1;
            }
            CHECK(gScore >= before + (dword) s->n * 6, "Punkte falsch");
            CHECK(gGain == gScore - before, "Wurf-Anzeige falsch");
            FinishDrop();
            CHECK(gBest >= gScore, "Rekord kleiner als Punkte");
            CHECK(gNcol >= 4 && gNcol <= 6, "Farbzahl %d", gNcol);
            for (x = 0; x < NSLOT; x++) CHECK(tColor[x] >= 1 && tColor[x] <= 6, "Farbe ausserhalb");
            if (!gOver) CHECK(gSel != NO_SEL && !tUsed[gSel], "naechste Form fehlt");
        }
        CHECK(gOver, "Spiel endet nicht");
        if (gScore > maxScore) maxScore = gScore;
    }
    printf("%d Wuerfe, %d Abraeumungen, laengste Kette %d, hoechste Punkte %lu\n",
           drops, clears, maxChain, (unsigned long) maxScore);
    printf(fails ? "%d FEHLER\n" : "Alles in Ordnung.\n", fails);
    return fails != 0;
}
