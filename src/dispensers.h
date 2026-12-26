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

// The animated lids share a 36x28 canvas, with the original registration
// preserved relative to the unlocked frame. Unpack directly into the screen.
static void binFrame(int bin, int pose, int x, int y) {
    Image size = images[BINS + bin];
    const uint16_t *data = (const uint16_t *)(pack + images[BIN_LIDS + bin * 15 + pose].offset);
    Color palette[16];
    for (int i = 0; i < 16; i++)
        palette[i] = expand4444(data[i]);
    for (int j = 0; j < size.h; j++) {
        int row = (j * 28 + 14) / size.h * 36;
        int py = y - size.h / 2 + j;
        if ((unsigned)py >= 272)
            continue;
        for (int i = 0; i < size.w; i++) {
            int px = x - size.w / 2 + i;
            if ((unsigned)px >= 480)
                continue;
            int n = row + (i * 36 + 18) / size.w;
            Color c = palette[(data[16 + n / 4] >> ((n % 4) * 4)) & 15];
            if (c >> 24)
                screen[py][px] = (c >> 24) == 255 ? c : blend(screen[py][px], c, c >> 24);
        }
    }
}
static void toppingRack(Ticket *t) {
    int p = t->phase, closingBins = p == SERVE;
    // ToppingSauceBottle hides vertically at -93 with tweenSpeed 1.33333.
    int home = handheld ? 66 : 60;
    int time = closingBins ? 12 - t->flow : t->binAge;
    int distance = (home + 53) >> (2 * clip(time, 0, 4));
    int bottleY = closingBins ? distance - 53 : home - distance;
    for (int i = 0; i < 6; i++) {
        if (!available(topsAt[i]) || (p == TOPPING && i == t->sel) ||
            (t->returnTicks && i == t->returnTool))
            continue;
        center(BOTTLES + i, bottleX(i), bottleY);
    }
    for (int i = 0; i < 10; i++) {
        int bx = binX(i), by = binY(i), id = BINS + i;
        if (!available(topsAt[i + 6]))
            continue;
        if (closingBins && time >= 12) {
            center(BIN_CLOSED, bx - (i < 5 ? 4 : 0), by + (i < 5 ? 1 : 8));
        } else if (closingBins || (time < 16 && !t->pos && !t->layer)) {
            binFrame(i, closingBins ? 8 + clip(time / 2, 0, 6) : time / 2, bx, by);
        } else if (i + 6 == t->sel) {
            int down = (p == TOPPING && t->pos && (keys & X)) || (p == PLACE && t->drop > 5);
            int art = BIN_ACTIVE + 4 * i + (down ? 3 : min(2, t->selectionAge));
            int w = images[id].w, h = images[art].h * w / images[art].w;
            scaled(art, bx, by + (images[id].h - h) / 2, w, h);
            focusMark(bx, by - 26);
        } else
            center(id, bx, by);
    }
}
