static int bottleX(int i) {
    if (handheld)
        return (i < 3 ? 33 : 282) + 39 * (i % 3);
    return (int[]){310, 347, 61, 24, 99, 273}[i];
}
static int binX(int i) {
    if (handheld)
        return (i < 5 ? 47 : 301) + (i % 5 % 2) * 59;
    return (int[]){86, 263, 329, 263, 329, 37, 37, 86, 329, 86}[i];
}
static int binY(int i) {
    if (handheld)
        return 127 + (i % 5 / 2) * 39;
    return (int[]){153, 190, 190, 152, 116, 191, 152, 190, 154, 116}[i];
}
static void returnDispenser(const Ticket *t, int x, int base) {
    if (!t->returnTicks)
        return;
    int v = t->returnTool, remaining = t->returnTicks;
    int tx = v < 6 ? bottleX(v) : binX(v - 6);
    int ty = v < 6 ? (handheld ? 66 : 60) : binY(v - 6);
    int fromX = x + t->returnX;
    int fromY = base - heights[t->size] + 6 + t->returnY - (v < 6 ? 21 : 8);
    int a = remaining * remaining;
    int bx = tx + (fromX - tx) * a / 64;
    int by = ty + (fromY - ty) * a / 64 - remaining * (8 - remaining);
    if (v < 6) {
        int angle = (tx < x ? 1 : -1) * (36 * a / 64);
        turnArt(BOTTLES + v, bx, by, angle, 256 - 11 * remaining);
    } else {
        int pose = remaining >= 7 ? 1 : 0;
        center(SCOOP + pose, bx + 12, by);
        if (!pose)
            center(SCOOP + 3, bx, by - 2);
    }
}
static void drawDispenser(const Ticket *t, int x, int base) {
    int v = t->sel;
    if (t->returnTicks && v == t->returnTool)
        return;
    int held = t->squeeze;
    int age = t->pos ? 6 : min(6, t->selectionAge);
    int originX = v < 6 ? bottleX(v) : binX(v - 6);
    int originY = v < 6 ? (handheld ? 66 : 60) : binY(v - 6);
    int bx = x + nozzleX(t->aim);
    int by = base - heights[t->size] + 6 + nozzleY(t);
    int lift = 3 * (3 - held);
    int travel = (6 - age) * (6 - age);
    bx += (originX - bx) * travel / 36;
    int cy = by - (v < 6 ? 21 : 8) - lift;
    cy += (originY - cy) * travel / 36;
    if (v < 6) {
        int id = held ? SQUEEZE + v : BOTTLES + v;
        int angle = (originX < x ? 1 : -1) * (36 - travel);
        int scale = held ? 212 : 256 - age * 15;
        turnArt(id, bx, cy, angle, scale);
    } else {
        /* Follow spoonMC's idle, tip, pour and release poses. */
        int pose = held == 3 && t->pos >= 3 ? 2 : held ? 1 : 0;
        int shake = held ? tipWave(t->pos * 3 / toppingSpec[v].rate) : 0;
        int sy = cy + shake;
        center(SCOOP + pose, bx + 12, sy + (pose == 0 ? 4 : 0));
        int level = 14 * t->pos / 70;
        if (level < 14) {
            int src = SCOOP_FILL + v - 6;
            scaled(src, bx, sy - 5 + level / 2, 25, 14 - level);
        }
        if (!pose)
            center(SCOOP + 3, bx, sy + 2);
    }
    if (t->pos && age == 6) {
        /* Small remaining-quantity display beside the moving tool. */
        int tx = bx + (v < 6 ? 16 : -20);
        int ty = max(14, cy - 7);
        pill(tx - 2, ty - 2, 7, 23, 3, INK);
        int n = (70 - t->pos) * 19 / 70;
        rect(tx, ty + 19 - n, 3, n, WHITE);
    }
}
