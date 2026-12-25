/* Compact ABGR4444 rotation for dispenser flips, tumbling sprinkles and
   garnish tilt. The same angle table drives the mixer dials. */
static void turnArt(int id, int x, int y, int angle, int scale) {
    Image a = images[id];
    const uint16_t *src = (const uint16_t *)(pack + a.offset);
    angle = (angle + 144) % 72;
    if (!angle && scale == 256) {
        center(id, x, y);
        return;
    }
    int c = dialAngles[angle][0], s = dialAngles[angle][1];
    int w = ((abs(c) * a.w + abs(s) * a.h) * scale + 131071) >> 17;
    int h = ((abs(c) * a.h + abs(s) * a.w) * scale + 131071) >> 17;
    c = c * 256 / scale;
    s = s * 256 / scale;
    for (int j = max(-h, -y); j <= min(h, 271 - y); j++) {
        int start = max(-w, -x);
        int u = (a.w << 7) + c * start + s * j;
        int v = (a.h << 7) - s * start + c * j;
        for (int i = start; i <= min(w, 479 - x); i++, u += c, v -= s) {
            if ((unsigned)(u >> 8) >= (unsigned)a.w || (unsigned)(v >> 8) >= (unsigned)a.h)
                continue;
            unsigned z = src[(v >> 8) * a.w + (u >> 8)];
            if (z >> 12) {
                Color *dst = &screen[y + j][x + i];
                *dst = (z >> 12) == 15 ? expand4444(z) : blend(*dst, expand4444(z), (z >> 12) * 17);
            }
        }
    }
}
static void sauceStroke(int x, int y, int px, int py, int width, Color color) {
    int dx = px - x, dy = py - y;
    int n = max(1, max(abs(dx), abs(dy)));
    Color gloss = blend(color, WHITE, 73);
    for (int i = 0; i <= n; i++) {
        int sx = x + i * dx / n, sy = y + i * dy / n;
        rect(sx - width / 2, sy - width / 2, width, width, color);
        if (abs(dx) >= abs(dy))
            rect(sx, sy - width / 2, width - 1, 1, gloss);
        else
            rect(sx - width / 2, sy, 1, width - 1, gloss);
    }
}
static void drawPourLayer(const Ticket *t, int l, int x, int rim) {
    const PourLayer *p = t->toppings + l;
    int v = t->chosen[l], prevX = 0, prevY = 0, prevMiss = 0;
    for (int i = 0; i < p->count; i++) {
        const PourDrop *d = p->pieces + i;
        int falling = d->y < d->land * 2 && t->phase != DONE;
        if (d->miss && !falling)
            continue;
        int px = x + d->x, py = rim + (falling ? d->y / 2 : d->land);
        if (v < 2) {
            int age = falling ? min(4, d->speed / 2) : min(7, 4 + d->rest);
            center(FRESH_CREAM + 8 * v + age, px, py);
        } else if (v < 6) {
            int width = (v == 4 ? 1 : 0) + (falling ? 3 : 4);
            Color c = sauceShades[v - 2][(i / 4) % 3];
            int link = d->link && d->miss == prevMiss && abs(py - prevY) < 12;
            if (link && !falling && i + 1 < p->count && p->pieces[i + 1].link && !p->pieces[i + 1].miss)
                py = (prevY + 2 * py + rim + p->pieces[i + 1].land + 2) / 4;
            sauceStroke(px, py, link ? prevX : px, link ? prevY : py, width, c);
            if (!falling && i % 17 == 5) {
                int length = min((int)d->rest, 3 + d->variant % 6);
                sauceStroke(px, py, px, py + length, width, c);
                pill(px - 2, py + length - 2, 4, 4, 2, c);
            }
            prevX = px;
            prevY = py;
            prevMiss = d->miss;
        } else {
            int a = crumbFirst[v - 6], count = crumbFirst[v - 5] - a;
            int tilt = (d->variant % 72 + (falling ? (d->y / 2 - d->land) / 3 : 0));
            turnArt(CRUMBS + a + d->variant % count, px, py, tilt, 256);
        }
    }
}
static void drawGarnish(const Ticket *t, int x, int rim, int slotIndex) {
    int k = t->choices[slotIndex] - 11;
    int first = garnishFirst[k], n = garnishFirst[k + 1] - first;
    int id = GARNISH_POSE + first + (slotIndex + t->id) % n;
    int side = slotIndex % 3 - 1;
    int dx = side * 22;
    int height = surfaceHeight(t, t->layer - 1, dx);
    int stacked = slotIndex >= 3 && t->choices[slotIndex - 3] >= 11;
    int land = rim - height - (stacked ? 18 : 0) - images[id].h / 3 + abs(side) * 2;
    /* PlaceableTopping starts at 14 Flash units/tick and gains one per tick. */
    int age = t->phase == DONE ? 20 : t->garnishAge[slotIndex];
    int distance = (14 * age + age * (age - 1) / 2) / 2;
    int start = min(land - 22, 47);
    int y = min(land, start + distance);
    int tilt = side * min(3, max(0, age - 3));
    turnArt(id, x + dx + side * min(5, (land - y) / 6), y, tilt, 256);
}
static void drawToppings(const Ticket *t, int x, int rim) {
    int layers = t->layer + (t->phase == TOPPING && t->pos > 0);
    for (int l = 0; l < layers; l++)
        drawPourLayer(t, l, x, rim);
    for (int i = 0; i < t->order.places; i++)
        if (t->choices[i] >= 11)
            drawGarnish(t, x, rim, i);
}
