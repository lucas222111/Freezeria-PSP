static int cellY(int y) {
    return y < 7 ? 3 + 20 * y : 144 + 27 * (y - 7);
}
static void furnishing(int i, int x, int y) {
    int cx = x * 30 + decor[i].w * 15;
    int cy = cellY(y) + (y < 7 ? decor[i].h * 10 : 25 - images[DECOR + i].h / 2);
    center(DECOR + i, cx, cy);
}
static void lineGuest(Ticket *t, int line) {
    int x = (t->walkX + 47) * 480 / 640;
    if (x > 540)
        return;
    int y = line == 7 ? AS_waitLineTargetY : line == 8 ? AS_leaveLineTargetY : AS_orderLineTargetY;
    int pose = !t->still      ? Guest_walk + t->walkFrame
               : t->still < 5 ? Guest_walktostand + t->still - 1
                              : Guest_stand + (t->still - 5) % 277;
    if (t->activityTime && t->seat >= 0) {
        int i = save.layout[t->seat] - 1;
        propVariant = i == 56 || i == 32 ? 1 : i == 39 || i == 45 ? 2 : 0;
        pose = t->activityStart + t->activityLength - t->activityTime;
    }
    actor(t->id, pose, x, (y + 194) * 272 / 480, line == 8 ? -112 : 112);
    propVariant = 0;
}
static void lobby(int waiting) {
    static int cachedWall, cachedFloor, cachedOrigin, front;
    static uint8_t layout[160];
    int split = waiting ? 8 : 10;
    int same = cachedWall == save.wall && cachedFloor == save.floor && cachedOrigin == origin &&
               front == split && !memcmp(layout, save.layout, sizeof(layout));
    if (!same || !reuseScene(BG_LOBBY)) {
        cachedWall = save.wall;
        cachedFloor = save.floor;
        cachedOrigin = origin;
        front = split;
        memcpy(layout, save.layout, sizeof(layout));
        for (int x = 0; x < 480; x += 62) {
            draw(DECOR + save.wall, x, 0);
            draw(DECOR + save.floor, x, 144);
        }
        draw(BACKGROUND, 0, 0);
        int wall = save.wall - 72;
        blit(MOLDING + (wall == 5 ? 18 : wall > 5 ? wall - 1 : wall), 0, 41, 480, 107, 0);

        for (int row = 0; row < split; row++) {
            for (int x = 0; x < 16; x++) {
                int j = row * 16 + x, i = save.layout[j] - 1;
                if (i >= 0 && j != origin)
                    furnishing(i, x, row);
            }
        }
        storeScene(BG_LOBBY);
    }
    if (waiting) {
        for (int row = 7; row < 10; row++) {
            if (row >= split)
                for (int x = 0; x < 16; x++) {
                    int i = save.layout[row * 16 + x] - 1;
                    if (i >= 0)
                        furnishing(i, x, row);
                }
            for (int j = arrived - 1; j >= 0; j--) {
                Ticket *t = jobs + j;
                int line = t->phase == DONE ? 8 : j < taken ? 7 : 9;
                if (row == line)
                    lineGuest(t, line);
            }
        }
    }
    if (ribbonActive() && state != EDITOR)
        center(RIBBON, 32, 52);
}
static void orderScreen(void) {
    lobby(1);
    draw(closing ? CLOSING + min(9, closing / 2) : OPEN_SIGN, 404, 133);
    if (guide == 1 || guide == 6) {
        if (guide == 6 && jobs[taken].still)
            center(TAKE, 114, 62 - wave(18) / 6);
        return;
    }
    if (taken < arrived) {
        int id = jobs[taken].id;
        if (jobs[taken].still)
            center(TAKE, 114, 62 - wave(18) / 6);
        title(286, 56, 1, recipes[id].name);
        if (id < 7)
            center(CLOSER_SIGN + (id == 0), 280, 90);
        else {
            stars(248, 90, save.stars[id]);
            if (save.stars[id] >= 5)
                scaled(SEALS + save.stars[id] / 5 - 1, 355, 83, 32, 32);
        }
        prompt("X  Take order");
    } else {
        title(241, 66, 1, arrived == total ? "Last orders!" : "Open");
        prompt("X  Back to kitchen");
    }
    title(219, 211, 3, fmt("Day %d     %d / %d served     %s", save.day, served, total, cash(dayTips)));
}
static void serveCounter(void) {
    rect(0, 177, 480, 63, RGB(58, 55, 56));
    rect(0, 177, 480, 42, RGB(0, 183, 0));
    rect(0, 177, 480, 2, RGB(0, 97, 5));
    rect(0, 217, 480, 6, RGB(0, 112, 0));
    Ticket *t = jobs + active;
    int age = state == RESULT ? frame - tipImpact(t) : 0;
    int amount = dayTips - (age < 0 ? t->tip : 0);
    const short *p = jarBounce[t->tip ? clip(age, 0, 12) : 0];
    blit(JAR_FILL + jarLevel(amount), 338 - p[0] / 2, 211 + p[2] - p[1], p[0], p[1], 0);
}
static void conversation(void) {
    Ticket *t = jobs + active;
    Recipe *o = &t->order;
    lobby(0);
    int n = speechStep(t), speaking = n >= 0 && n < orderParts(t);
    int beat = speaking ? (frame - AS_shorterTimingSpacing) % orderSpacing(t) : 0;
    actor(t->id, speaking ? Guest_takeorder + beat : Guest_stand, 277, 262, 213);
    serveCounter();
    worker(save.worker, save.hat,
           speaking ? Worker_takeorder + min(24, beat)
           : n < 0  ? Worker_starttakeorder + min(9, frame)
                    : 508,
           69, 286, 191);
    title(227, 185, 1, o->name);
    stars(188, 210, save.stars[t->id]);
    if (save.stars[t->id] >= 5)
        scaled(SEALS + save.stars[t->id] / 5 - 1, 296, 202, 32, 32);
    if (speaking) {
        int icon = n == 0             ? GLASS + o->size
                   : n == 1           ? MIXIN + o->mix
                   : n == 2           ? SYRUP + o->syrup
                   : n == 3           ? SWIRL + o->blend
                   : n < 4 + o->count ? TOP + o->top[n - 4]
                                      : 0;
        int closer = t->id < 7;
        const unsigned char *box = balloon[closer][min(18, beat)];
        int x = 166 + (box[0] - 2) / 3, y = 65 + (box[1] - 6) / 2;
        int w = (box[2] - box[0]) / 2, h = (box[3] - box[1]) / 2;
        scaled(SPEECH + closer, x + 12, y, w, h);
        if (icon) {
            int zoom = min(100, 100 * h / (closer ? 89 : 75));
            int scale =
                min(44 * 256 / images[icon].w, (n == 3 ? 25 : 40) * 256 / images[icon].h) * zoom / 100;
            scaled(icon, x, y, (images[icon].w * scale + 128) >> 8, (images[icon].h * scale + 128) >> 8);
        } else
            for (int j = 0; j < 3; j++) {
                int a = o->place[(n - 4 - o->count) * 3 + j];
                if (a >= 0)
                    scaled(PLACED + a - 11, x + (j - 1) * 22, y, 21, 24);
            }
    }
    flashTicket(o, active);
    flashBottom(1);
    if (!guide)
        title(240, 225, 3, "X   Skip");
}
