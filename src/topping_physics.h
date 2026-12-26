/* CupTopper uses one gravity step per Flash tick. Y and velocity are in
   half pixels, relative to the lip, independent of the station layout. */
static int nozzleX(int aim) {
    return aim * 2 / 3;
}
static int surfaceHeight(const Ticket *t, int layer, int x) {
    if (layer < 0)
        return 0;
    const uint16_t *h = t->toppings[layer].height;
    int u = clip(x + 32, 0, 63);
    return (h[u / 4] * (4 - u % 4) + h[u / 4 + 1] * (u % 4) + 32) / 64;
}
static int nozzleY(const Ticket *t) {
    int headroom = (int[]){78, 63, 43}[t->size];
    int raised = 0;
    for (int l = 0; l < t->layer; l++)
        raised += t->chosen[l] < 2 ? 17 : 3;
    return -min(headroom, 36 + raised + (2 - t->size) * 9);
}
static int tipWave(int i) {
    return dialAngles[(i * 34 / 10) % 72][1] / 145;
}
static void dispense(Ticket *t) {
    int l = t->layer, v = t->chosen[l], capacity = toppingSpec[v].capacity;
    PourLayer *p = t->toppings + l;
    if (!t->pos && l)
        memcpy(p->height, p[-1].height, sizeof(p->height));
    /* Preserve the controller's 70 grading samples while dispensing the
       original number of pieces, including sparse spoonfuls. */
    int count = ((t->pos + 1) * capacity + 69) / 70;
    while (p->count < count) {
        int n = p->count++;
        PourDrop *d = &p->pieces[n];
        unsigned seed = 1013904223u + (n + 131 * l + 71 * v + 37 * t->id) * 1664525u;
        seed = (seed ^ (seed >> 16)) * 2246822519u;
        int spread = toppingSpec[v].nudge;
        int jitter = (int)((seed >> 12) % (spread + 1)) - spread / 2;
        int x = nozzleX(t->aim) + (v < 6 ? tipWave(n) : jitter);
        d->variant = seed >> 24;
        d->x = x;
        d->y = 2 * nozzleY(t);
        d->link = n && p->continuous && abs(x - p->pieces[n - 1].x) <= 6;
        p->continuous = 1;
        d->miss = t->aim < -48 || t->aim >= 48;
        if (d->miss) {
            d->x = x < 0 ? min(-39, x) : max(39, x);
            d->land = (int[]){62, 83, 108}[t->size] + 14;
            continue;
        }
        /* Reserve room in emission order, so a second layer can start
           while the last drops of the previous one are still in flight. */
        x = clip(x, -31, 31);
        int support = surfaceHeight(t, l, x);
        if (v < 2) {
            x = clip(x + jitter, -30, 30);
            int left = surfaceHeight(t, l, x - 5), right = surfaceHeight(t, l, x + 5);
            x = clip(x + clip((left - right) / 2, -3, 3), -30, 30);
            support = surfaceHeight(t, l, x);
        }
        d->x = x;
        int ripple = dialAngles[((n + 6) * 34 / 10) % 72][1];
        int depth = v < 2 ? (int)(seed % 5) - 2 : v < 6 ? 6 + ripple * 4 / 256 : (int)(seed % 13) - 2;
        d->land = (v < 2 ? 3 : -3) + abs(x) * abs(x) / 210 + depth - support;
        /* A narrow deposit grows into a mound. Heights are in sixteenths
           of a pixel so even the thin sauce layers affect later toppings. */
        for (int j = 0; j < 17; j++) {
            int distance = abs(x - (j * 4 - 32));
            int add = v < 2 ? max(0, 22 - distance * 2) : max(0, 5 - distance / 2);
            if (v < 2 && abs(x) > 23)
                add = add * (40 - abs(x)) / 17;
            int limit = (int[]){62, 52, 34}[t->size];
            p->height[j] = min(limit * 16, p->height[j] + add);
        }
    }
}
static void moveToppings(Ticket *t) {
    if (t->phase < TOPPING || t->phase >= DONE)
        return;
    if (t->phase != SERVE && t->flow <= 5 && t->binAge < 16)
        t->binAge++;
    for (int l = 0; l < 4; l++) {
        PourLayer *p = &t->toppings[l];
        for (int i = p->settled; i < p->count; i++) {
            PourDrop *d = p->pieces + i;
            if (d->y < d->land * 2) {
                d->speed = min(d->speed + 1, toppingSpec[t->chosen[l]].speed);
                d->y = min(d->land * 2, d->y + d->speed);
            } else if (d->rest < 8)
                d->rest++;
            if (i == p->settled && d->rest == 8)
                p->settled++;
        }
    }
    for (int i = 0; i < 6; i++)
        if (t->garnishAge[i] < 20)
            t->garnishAge[i]++;
    if (t->returnTicks) {
        t->returnTicks--;
        if (t->phase == TOPPING && t->sel == t->returnTool && !t->pos)
            t->selectionAge = 0;
    }
    if (t->phase == SERVE && t->spoonAge < 15)
        t->spoonAge++;
    if (t->squeeze)
        t->squeeze--;
    if (t->phase == TOPPING && (!(keys & X) || t != jobs + active || station != 3))
        t->toppings[t->layer].continuous = 0;
}
