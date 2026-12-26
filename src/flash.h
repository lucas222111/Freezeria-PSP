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
        if (!disabled && (transferring(jobs + active) ? 2 : station) == i)
            rect(x - 24, 269, 48, 2, WHITE);
    }
    center(PAUSE_BTN, 445, 257);
    center(muted ? SOUND_OFF : SOUND_ON, 467, 257);
    if (!disabled) {
        if (arrived > taken && station != 0)
            center(ALERT, 120, 241);
        for (int k = 0; k < 4; k++) {
            int j = mixerUser(k);
            if (j >= 0 && (inBlendZone(jobs + j) || jobs[j].burned))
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
    int readyAge = transferring(jobs + active) ? 12 - jobs[active].flow : -1;
    int shift = readyAge >= 0 && readyAge < 15 ? coasterMove[readyAge][0] : 0;
    center(BIN_GREEN, 322 + shift, 222);
    for (int i = 0; i < 4; i++) {
        int x = 111 + i * 76, j = mixerUser(i);
        draw(CLIP, x - 35, 37);
        drawWhisk(i, lifting && j == active ? -1 : j, x);
        draw(MIXER_HEAD, x - 35, 0);
        mixerCup(j, x, 169);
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
        if (j >= 0 || selected == i) {
            Ticket *v = j >= 0 ? jobs + j : t;
            int mark = target[v->order.blend] * 60 / 3600 - 30;
            int my = 70 - mark * mark / 255;
            rect(x + mark - 2, my, 5, 11, INK);
            rect(x + mark - 1, my + 1, 3, 9, GREEN);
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
        if (j >= 0 && taken - served > 1)
            title(x - 21, 37, 3, fmt("%02d", j + 1));
        if (!lifting && i == selected)
            focusMark(x, 41);
    }
    looseCup(t);
    if (lifting)
        return;
    if (t && t->phase == READY)
        title(227, 212, 0,
              motors[selected].stopped   ? "Too hot"
              : mixerUser(selected) >= 0 ? "Busy"
                                         : "X  Start mixing");
    else if (!t && !transferring(jobs + active) && !guide)
        title(227, 212, 3,
              served < taken ? fmt("X  Go to %s", stations[destStation(jobs + active)]) : "X  Order");
    else if (t)
        title(227, 212, 0,
              t->burned                           ? "Circle  Move cup"
              : inBlendZone(t)                    ? "X  Stop!"
              : t->blend > target[t->order.blend] ? "X  Stop (late)"
                                                  : fmt("X  Stop at %s%s", blends[t->order.blend],
                                                        owns(t->mixer + 1) ? "    O  Boost" : ""));
}
// Render full-size details once per moving slip. Reuse the same two
// scratch buffers even when the entire rail shifts after an order.
static void movingTicket(int i, int x, int top, int scale) {
    enum { W = 97, H = 188 };
    static Color saved[H][W], ink[H][W];
    if (x == 430 && top == 7 && scale == 100) {
        flashTicket(&jobs[i].order, i);
        return;
    }
    if (scale == 25) {
        scaled(ORDERSLIP, x, top + 23, 24, 47);
        mid(x, top + 1, 3, RED, fmt("%d", i + 1));
        scaled(MIXIN + jobs[i].order.mix, x - 5, top + 36, 10, 10);
        scaled(SYRUP + jobs[i].order.syrup, x + 5, top + 36, 10, 10);
        int v = SWIRL + jobs[i].order.blend;
        scaled(v, x, top + 23, 10, 10);
        return;
    }
    for (int j = 0; j < H; j++)
        memcpy(saved[j], &screen[j + 7][382], sizeof(saved[j]));
    flashTicket(&jobs[i].order, i);
    for (int j = 0; j < H; j++) {
        memcpy(ink[j], &screen[j + 7][382], sizeof(ink[j]));
        memcpy(&screen[j + 7][382], saved[j], sizeof(saved[j]));
    }
    int w = W * scale / 100, h = H * scale / 100, left = x - w / 2;
    int du = (W << 16) / w, dv = (H << 16) / h;
    for (int j = 0; j < h && top + j < 272; j++) {
        Color *src = ink[(j * dv + dv / 2) >> 16];
        for (int k = max(0, -left); k < min(w, 480 - left); k++)
            screen[top + j][left + k] = src[(k * du + du / 2) >> 16];
    }
}
static void ticketRail(void) {
    int selected = ticketFocus();
    for (int pass = 0; pass < 2; pass++)
        for (int i = 0; i < taken; i++) {
            if (jobs[i].phase == DONE || (i == selected) != pass)
                continue;
            TicketPose a = slip[i];
            if (!a.scale)
                a = i == selected ? (TicketPose){430, 7, 100} : (TicketPose){25 + i * 36, 5, 25};
            movingTicket(i, a.x, a.y, a.scale);
            if (pass && holdingTicket())
                focusMark(a.x, a.y - 10);
        }
}
static void flashHud(Ticket *t) {
    draw(LINE, 0, 0);
    ticketRail();
    if (taken > served + 1 && !guide && !station)
        title(44, 10, 3, "Hold Square");
    flashBottom(state == DELIVERY);
    if (state == DELIVERY)
        return;
    if (holdingTicket()) {
        draw(CHECKER, 0, 240);
        mid(240, 249, 3, WHITE, "Left/Right  Pick     Down  Pull     Release  Hang     Circle  Cancel");
        return;
    }
    if (transferring(t) || (station == 3 && t->phase == SERVE))
        return;
    if (!guide && (station == 1 || station == 3))
        draw(TRASH_BTN, 11, 215);
    if (station == 3 && (!guide || t->phase == SERVE))
        draw(FINISH_BTN, 275, 215);
}
