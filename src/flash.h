/* Flash HUD, based on GameHUD, Ticket and MixScreen. */
static void flashTicket(Recipe *o, int index) {
    int x = 430;
    int visible = state == TALK ? speechStep(jobs + active) : 100;
    int lift = visible < 0 ? max(0, 10 - frame) : 0;
    int y = 7 - 2 * lift * lift;
    draw(ORDERSLIP, x - 48, y);
    text(x - 42, y + 4, 1, RGB(231, 143, 148), fmt("%02d", index + 1));
    if (visible < 0)
        return;
    int step = o->count + o->places / 3 > 5 ? 14 : 16;
    for (int i = 0; i < o->count && i + 4 <= visible; i++)
        strip(o->top[i], x, 105 - i * step);
    for (int i = 0; i < o->places && 4 + o->count + i / 3 <= visible; i++)
        if (o->place[i] >= 0) {
            int v = PLACED + o->place[i] - 11;
            scaled(v, x + 26 * (i % 3 - 1), 105 - (o->count + i / 3) * step, images[v].w * step / 20,
                   images[v].h * step / 20);
        }
    if (visible >= 3) {
        rect(x - 35, 114, 70, 10, RGB(214, 122, 131));
        for (int i = 0; i < 4; i++)
            rect(x - 34 + i * 17, 115, 16, 8, WHITE);
        int w = (o->blend + 1) * 17;
        rect(x - 35, 114, w, 10, INK);
        rect(x - 34, 115, w - 1, 8, o->blend == 0 ? RGB(247, 197, 251) : o->blend == 1 ? VIOLET : BLUE);
        center(SWIRL + o->blend, x - 35 + w, 119);
    }
    if (visible >= 1)
        center(MIXIN + o->mix, x - 22, 145);
    if (visible >= 2)
        center(SYRUP + o->syrup, x + 22, 145);
    for (int i = 0; i < 3; i++) {
        int h = 11 + i * 4;
        scaled(GLASS + i, x - 36 + i * 14, 190 - h / 2, 13, h);
        if (i != o->size)
            for (int v = 190 - h; v < 190; v++)
                for (int u = x - 42 + i * 14; u <= x - 30 + i * 14; u++)
                    screen[v][u] = blend(screen[v][u], RGB(255, 216, 220), 200);
    }
    mid(x + 30, 167, 2, RGB(226, 130, 140), o->size == 0 ? "S" : o->size == 1 ? "M" : "L");
}
static void flashBottom(int disabled) {
    draw(CHECKER, 0, 240);
    center(MENU_BTN, 27, 257);
    for (int i = 0; i < 4; i++) {
        int x = 120 + i * 79;
        center((disabled ? TABS_OFF : TABS) + i, x, 256);
        if (!disabled && station == i)
            rect(x - 24, 269, 48, 2, WHITE);
    }
    center(PAUSE_BTN, 445, 257);
    center(muted ? SOUND_OFF : SOUND_ON, 467, 257);
    if (!disabled) {
        if (arrived > taken && station != 0)
            center(ALERT, 120, 241);
        for (int k = 0; k < 4; k++) {
            int j = mixerUser(k);
            if (j >= 0 && abs(jobs[j].blend - target[jobs[j].order.blend]) <= 150)
                center(ALERT, 250 + 18 * k, 241);
        }
    }
}
static void motorEffect(int k, int x, int y) {
    int f = motors[k].fx;
    if (!f)
        return;
    for (const struct Puff *p = smoke[f - 1]; p->size; p++)
        scaled(PUFF, x + p->x, y + p->y, p->size, p->size * 9 / 8);
    if (motors[k].stopped && tick % 16 < 10)
        label(x, y + 14, 62, "HOT");
}
static void dial(Ticket *v, int x, int y) {
    if (v->burned)
        return;
    int stage = v->blend / 900;
    int f = stage ? min(stage * 10 - 1, (stage - 1) * 10 + (stage == 1) + v->blend % 900) : 0;
    const uint16_t *src = (const uint16_t *)(pack + images[DIAL + f].offset);
    int c = dialAngles[v->spin][0], s = dialAngles[v->spin][1];
    for (int j = -7; j <= 7; j++)
        for (int i = -7; i <= 7; i++) {
            int u = (i * c + j * s + 1536) >> 8, w = (j * c - i * s + 1536) >> 8;
            if ((unsigned)u >= 12 || (unsigned)w >= 12)
                continue;
            unsigned z = src[12 * w + u], a = z >> 12;
            if (!a)
                continue;
            Color col = 0xff000000u | (((z & 15) | ((z & 240) << 4) | ((z & 3840) << 8)) * 17u);
            screen[y + j][x + i] = blend(screen[y + j][x + i], col, a * 17);
        }
}
static void flashMix(Ticket *t) {
    int selected = t ? (t->phase == READY ? t->sel : t->mixer) : -1;
    background(MIXROOM, 0, 0);
    draw(WAIT_TRACK, -118, 173);
    draw(TRASH_TRACK, -40, 211);
    draw(NEXT_TRACK, 480 - images[NEXT_TRACK].w, 211);
    center(BIN_RED, 119, 222);
    int readyAge = t && t->phase == MIXING ? t->blend - target[t->order.blend] : -1;
    int shift = readyAge >= 0 && readyAge < 15 ? coasterMove[readyAge][0] : 0;
    center(BIN_GREEN, 322 + shift, 222);
    for (int i = 0; i < 4; i++) {
        int x = 111 + i * 76, j = mixerUser(i);
        draw(CLIP, x - 35, 37);
        drawWhisk(j, x);
        draw(MIXER_HEAD, x - 35, 0);
        if (j >= 0)
            drink(jobs + j, x, 169 + jobs[j].flow * jobs[j].flow / 4, 1);
        else if (selected == i && t && t->phase == READY)
            drink(t, x, 169, 1);
        for (int k = 0; k < 3; k++) {
            if (owns(5 + k))
                scaled(ALARMS + k, x + (k - 1) * 20, 59, 18, 18);
            else {
                pill(x - 24 + k * 20, 56, 9, 9, 4, RGB(107, 104, 110));
                pill(x - 23 + k * 20, 57, 7, 7, 3, RGB(180, 178, 178));
            }
        }
        for (int k = -34; k <= 34; k++) {
            int y = 68 - k * k / 255;
            rect(x + k, y, 1, 15, RGB(200, 200, 202));
            rect(x + k, y + 1, 1, 2, WHITE);
            if (abs(k) < 31) {
                int pos = j < 0 ? 0 : jobs[j].blend;
                Color c = pos < 900    ? RGB(247, 199, 250)
                          : pos < 1800 ? RGB(170, 84, 243)
                          : pos < 2700 ? RGB(65, 45, 237)
                                       : RED;
                rect(x + k, y + 4, 1, 7, k + 30 < pos * 60 / 3600 ? c : RGB(46, 45, 50));
            }
        }
        if (j >= 0) {
            Ticket *v = jobs + j;
            if (v->heat)
                rect(x - 25, 200, 50 * v->heat / 2000, 4, v->burned ? RED : GOLD);
            int d = min(60, v->blend * 60 / 3600) - 30;
            dial(v, x + d, 75 - d * d / 255);
        }
        if (owns(i + 1))
            scaled(BASE + 1, x, 185, 53, 27);
        else
            mid(x, 178, 1, RGB(72, 69, 67), fmt("%d", i + 1));
        if (j >= 0)
            alarmMotion(jobs + j, x + (jobs[j].order.blend - 1) * 20, 44);
        motorEffect(i, x, 57);
        if (i == selected)
            focusMark(x, 41);
    }
    if (t && t->phase == READY)
        title(227, 212, 0, "X  Start mixing");
    else if (t)
        title(227, 212, 0,
              t->burned ? "Circle  Move cup"
              : abs(t->blend - target[t->order.blend]) <= 150
                  ? "X  Stop!"

                  : fmt("X  Stop at %s%s", blends[t->order.blend],
                        owns(t->mixer + 1) ? "    O  Boost" : ""));
}
static void flashHud(Ticket *t) {
    draw(LINE, 0, 0);
    int k = 0;
    for (int i = 0; i < taken; i++)
        if (i != active && jobs[i].phase != DONE) {
            int x = 22 + k++ * 42;
            scaled(ORDERSLIP, x, 39, 35, 66);
            mid(x, 7, 3, RED, fmt("%02d", i + 1));
            for (int j = 0; j < jobs[i].order.count; j++)
                scaled(TOP + jobs[i].order.top[j], x, 40 - j * 6, 10, 6);
            scaled(MIXIN + jobs[i].order.mix, x - 8, 55, 12, 12);
            scaled(SYRUP + jobs[i].order.syrup, x + 8, 55, 12, 12);
        }
    if (taken > served)
        flashTicket(&t->order, active);
    flashBottom(0);
    if (!guide && (station == 1 || station == 3))
        draw(TRASH_BTN, 11, 215);
    if (station == 3 && (!guide || t->phase == SERVE))
        draw(FINISH_BTN, 275, 215);
}
