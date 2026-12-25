/* Cup coordinates are relative to the actual glass base. Keep every liquid
   level and particle on the same scale as the Flash ingredient targets. */
static int pourAge(const Ticket *t) {
    return buildDuration(t->phase) - t->flow;
}
static int pouredBase(const Ticket *t, int h) {
    int amount = (int[]){AS_TARGET_FILL_SMALL, AS_TARGET_FILL_MEDIUM, AS_TARGET_FILL_LARGE}[t->size];
    int level = clip((amount + t->fillOffset) * h / (int[]){96, 135, 185}[t->size], 8, h - 12);
    if (t->phase == PICKMIX && t->flow) {
        /* The stream needs time to reach the base. Its rate increases
           during the fill, then the remaining tail drops from the spout. */
        int age = clip(pourAge(t) - 9, 0, 21);
        level = level * age * (age + 21) / (21 * 42);
    }
    return level;
}
static int ingredientFall(int n) {
    n = clip(n, 0, 20);
    return (14 * n + n * (n + 1) / 2 - max(0, n - 16) * max(0, n - 15) / 2) / 2;
}
static int mixDepth(const Ticket *t, int h, int base) {
    if (t->phase <= ADDMIX)
        return 0;
    int thickness = clip(8 + 8 * t->size + t->mixOffset / 2, 3, min(31, h - base - 12));
    if (t->phase == PICKSIR && t->flow) {
        int level = (handheld ? 122 : 113) - 6 - base;
        int depth = ingredientFall(pourAge(t)) - level;
        thickness = thickness * clip(depth, 0, 50) / 50;
    }
    return thickness;
}
/* Blit a range of rows from a compact animation. Parts behind the
   ice cream and above the dispenser are hidden, never stretched. */
static void buildSlice(int id, int x, int top, int minY, int maxY) {
    Image a = images[id];
    const uint16_t *tex = (const uint16_t *)(pack + a.offset);
    int left = x - a.w / 2;
    for (int y = max(0, max(top, minY)); y < min(272, min(top + a.h, maxY)); y++) {
        const uint16_t *row = tex + (y - top) * a.w;
        for (int i = max(0, -left); i < min(a.w, 480 - left); i++) {
            unsigned px = row[i];
            if (px >> 12) {
                Color *to = &screen[y][left + i];
                *to = (px >> 12) == 15 ? expand4444(px) : blend(*to, expand4444(px), (px >> 12) * 17);
            }
        }
    }
}
static void buildStream(Ticket *t, int x, int bottom) {
    int age = pourAge(t), h = heights[t->size];
    int base = pouredBase(t, h);
    int surface = bottom - 6 - base - mixDepth(t, h, base);
    int spout = handheld ? 104 : 99;
    if (t->phase == PICKMIX) {
        int first = 84 + max(0, age - 26) * 9;
        int tip = min(surface + 2, 84 + age * 14);
        int id = ICE_FLOW + (age < 9 ? age * 3 / 2 : 12 + (age - 9) % 12);
        if (tip > first) {
            int top = first;
            if (tip - top > images[id].h) {
                buildSlice(id, x, top, top, top + 30);
                top += 28;
            }
            buildSlice(id, x, top, top, tip);
        }
        if (age >= 9 && age < 32) {
            int swell = (age < 26 ? 4 : 32 - age);
            pill(x - 10, surface - swell, 20, swell + 3, 3, RGB(248, 245, 239));
        }
    } else if (t->phase == PICKSIR) {
        int tip = spout + ingredientFall(age);
        int id = FALL + t->mix * 7 + min(6, age);
        buildSlice(id, x, tip - images[id].h + 2, spout, surface + 3);
    } else if (t->phase == READY) {
        int distance = surface - spout;
        int contact = 0;
        while (contact < 16 && ingredientFall(contact) < distance)
            contact++;
        int f = age < contact ? min(3, age) : min(23, 4 + age - contact);
        int id = SQUIRT + 24 * t->syrup + f;
        int impact = min(surface, spout + ingredientFall(age));
        buildSlice(id, x, impact + 6 - images[id].h, spout, surface + 7);
    }
}
