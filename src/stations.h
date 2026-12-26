static const Color colors[] = {GREEN, VIOLET, ORANGE, BLUE};
static const char *const stations[] = {"Order", "Build", "Mix", "Top"};
static const Color sauces[] = {
    WHITE, RGB(126, 72, 47), RGB(84, 37, 20), RGB(220, 12, 67), RGB(231, 140, 20), RGB(77, 26, 152)};
static const int heights[] = {62, 83, 108};
static int wave(int period) {
    return abs(tick % (2 * period) - period);
}
static void label(int x, int y, int w, const char *s) {
    pill(x - w / 2, y, w, 21, 8, INK);
    mid(x, y + 3, 0, WHITE, s);
}
#include "actors.h"
#include "motion.h"
static void stars(int x, int y, int n) {
    for (int i = 0; i < 5; i++) {
        center(i < (n ? (n - 1) % 5 + 1 : 0) ? STAR : STAR_GRAY, x + i * 20, y);
    }
}
#include "counter.h"
#include "flash.h"
#include "lobby.h"
static void buildScreen(Ticket *t) {
    int p = t->phase;
    if (p == SIZE) {
        draw(MACHINE, 164, 9 + iceDrop[min(17, frame)][0]);
        for (int i = 0; i < 3; i++) {
            int x = 79 + 107 * i, h = heights[i], y = 207;
            if (t->size == i) {
                y -= wave(20) / 4;
                focusMark(x, y - h - 14);
            }
            draw(GLASS + i, x - 34, y - h);
            if (!available(sizesAt[i]))
                title(x, y - h / 2, 0, fmt("Rank %d", sizesAt[i] - 12));
            else
                title(x, y - h / 2 - 6, 1, sizes[i]);
        }
        prompt("Left / Right  Size     X  Set cup");
        return;
    }
    int x = handheld ? 201 : 185;
    int ice = p == POUR || (p == PICKMIX && t->flow > 9);
    int isMix = p == PICKMIX || p == ADDMIX || (p == PICKSIR && t->flow > 10);
    int choice = isMix ? t->mix : t->syrup;
    int dy = 0;
    if (ice) {
        int f = p == POUR ? 17 : clip(17 - (16 - t->flow) * 3, 0, 17);
        draw(MACHINE, x - 35, iceDrop[f][0]);
    } else {
        int pose = 17;
        if (p == PICKMIX)
            pose = 17 - 2 * t->flow;
        if (p == PICKSIR)
            pose = isMix ? (t->flow - 11) * 3 : 17 - 2 * t->flow;
        if (p == READY)
            pose = t->flow * 2;
        dy = dispenserDrop[clip(pose, 0, 17)][0];
        int a = isMix ? MIX_PANEL : SAUCE_PANEL;
        if (handheld)
            draw(a, x - 150, -33 + dy);
        else
            blit(a, x - 176, -32 + dy, 352, 161, 0);
        for (int side = 0; side < 2; side++) {
            int l = x + (handheld ? (side ? 51 : -147) : (side ? 59 : -172));
            rect(l, dy + (handheld ? 38 : 41), handheld ? 96 : 112, handheld ? 73 : 82,
                 isMix ? RGB(221, 221, 221) : RGB(162, 200, 255));
        }
        for (int i = 0; i < (isMix ? 8 : 6); i++) {
            int ax, ay;
            if (isMix) {
                static const int loc[] = {0, 1, 2, 6, 7, 5, 3, 4};
                int k = loc[i];
                ax = x + (k < 4 ? -131 : 68) + 42 * (k % 2);
                ay = 55 + 34 * ((k % 4) / 2);
                if (!handheld) {
                    ax = x + (k < 4 ? -153 : 78) + 48 * (k % 2);
                    ay = 65 + 38 * (k % 4 / 2);
                }
                ay += dy;
                rect(ax - 20, ay - 17, 40, 34, RGB(22, 21, 24));
                if (available(mixesAt[i])) {
                    if (i == choice)
                        pill(ax - 20, ay - 19, 41, 38, 3, GOLD);
                    scaled(MIXIN + i, ax, ay, 36, 32);
                }
            } else {
                static const int loc[] = {2, 1, 4, 5, 3, 0};
                int k = loc[i];
                ax = x + (k < 3 ? -133 : 74) + 30 * (k % 3);
                ay = 75;
                if (!handheld) {
                    ax = x + (k < 3 ? -155 : 80) + 36 * (k % 3);
                    ay = 86;
                }
                ay += dy;
                pill(ax - 13, ay - 32, 26, 64, 3, RGB(35, 40, 52));
                if (available(syrupsAt[i])) {
                    if (i == choice)
                        pill(ax - 15, ay - 34, 31, 68, 4, GOLD);
                    center(SYRUP_TUBE + i, ax, ay);
                    scaled(SYRUP + i, ax, ay, 21, 21);
                }
            }
        }
        rect(x - 43, 34 + dy, 86, handheld ? 57 : 78, isMix ? RGB(219, 219, 219) : RGB(126, 177, 255));
        if (!handheld && (p == ADDMIX || p == ADDSIR || t->flow))
            center(PRESS_BTN, x, 61 + dy);
        else
            center((isMix ? MIXIN : SYRUP) + choice, x, 57 + dy);
        if ((handheld && !t->flow) || (!t->flow && (p == PICKMIX || p == PICKSIR)))
            title(x, handheld ? 75 : 84, 0, isMix ? mixNames[choice] : syrups[choice]);
    }
    int cupX = x, cupY = handheld ? 226 : 212;
    if (p == POUR && t->pos < 7) {
        int remain = 7 - t->pos;
        cupX += (79 + 107 * t->size - x) * remain * remain / 49;
        cupY -= t->pos * remain;
    }
    cup(t, cupX, cupY);
    if (t->flow && (p == PICKMIX || p == PICKSIR || p == READY))
        buildStream(t, x, handheld ? 226 : 212);
    if (p == POUR || p == ADDMIX || p == ADDSIR) {
        int mx = handheld ? 90 : x;
        int my = handheld ? 149 : 93;
        center(METER, mx, my);
        int dx = mx - 51 + t->needle * 102 / AS_meterRange;
        rect(dx - 4, my - 5, 9, 16, INK);
        rect(dx - 2, my - 4, 5, 13, GREEN);
        if (handheld)
            title(mx, 116, 1, p == POUR ? "Ice cream" : isMix ? "Mix-in" : "Syrup");
        prompt("X  Pour in the green     Circle  Back");
    } else
        prompt(p == READY ? "Mix Station" : "D-pad  Choose     X  Select");
}
static void mixScreen(Ticket *t) {
    if (t && t->phase == READY)
        draw(WAIT_TRACK, -95, 183);
    int selected = t ? (t->phase == READY ? t->sel : t->mixer) : -1;
    for (int i = 0; i < 4; i++) {
        int x = 133 + 67 * i, j = mixerUser(i);
        draw(BASE + owns(i + 1), x - 34, 163);
        drawWhisk(i, lifting && j == active ? -1 : j, x);
        mixerCup(j, x, 181);
        if (j >= 0) {
            Ticket *v = jobs + j;
            if (v->heat)
                rect(x - 20, 210, 40 * v->heat / 2000, 3, v->burned ? RED : GOLD);
        }
        draw(MOTOR, x - 33, 34);
        int goal = j >= 0 ? jobs[j].order.blend : t ? t->order.blend : 1;
        int length = j >= 0 ? min(50, jobs[j].blend * 50 / 3600) : 0;
        int mark = x - 25 + target[goal] * 50 / 3600;
        for (int k = -24; k <= 24; k++) {
            int y = 64 - k * k / 310;
            rect(x + k, y, 1, 6, k + 25 < length ? RGB(204, 119, 248) : RGB(56, 48, 60));
        }
        if (j >= 0 || i == selected) {
            rect(mark - 2, 62, 5, 8, GREEN);
            if (j >= 0)
                dial(jobs + j, x - 25 + length, 66);
        }
        if (j >= 0)
            alarmMotion(jobs + j, x, 33);
        motorEffect(i, x, 57);
        if (!lifting && i == selected)
            focusMark(x, 32);
    }
    looseCup(t);
    if (lifting)
        return;
    if (t && t->phase == READY)
        prompt("Left / Right     X  Start");
    else if (t && t->burned)
        prompt("Circle  Move cup");
    else if (t && t->blend < 72)
        prompt(owns(selected + 1) ? "X  Stop     Circle  Boost" : "X  Stop at green");
    else if (t && abs(t->blend - target[t->order.blend]) <= 150)
        title(237, 232, 1, "X  Stop!");
    else if (!t && !transferring(jobs + active))
        prompt(taken > served ? "Square  Tickets" : "X  Go to Order");
}
#include "dispensers.h"
static void topScreen(Ticket *t) {
    Recipe *o = &t->order;
    int p = t->phase, x = handheld ? 200 : 182;
    if (p == SERVE) {
        int slide = deliveryOffset(), base = handheld ? 221 : 207;
        int holder = holderX() + (286 >> clip(12 - t->flow, 0, 12));
        if (x + slide < 530)
            cup(t, x + slide, base);
        returnDispenser(t, x, base);
        center(TICKET_HOLDER, holder + slide, holderY() + 39);
        if (state != DELIVERY && !guide && !holdingTicket()) {
            if (draggingSlip)
                focusMark(holder, holderY() - 13);
            title(169, 219, 3,
                  draggingSlip ? (overHolder() ? "Release stick" : "Move to green holder")
                               : "Stick  Drag ticket    X  Serve");
        }
        return;
    }
    for (int i = 0; i < 6; i++) {
        int bx = bottleX(i);
        if (!available(topsAt[i]) || (p == TOPPING && i == t->sel) ||
            (t->returnTicks && i == t->returnTool))
            continue;
        center(BOTTLES + i, bx + (bx < x ? -1 : 1) * t->flow * 14, handheld ? 66 : 60);
    }
    for (int i = 0; i < 10; i++) {
        int bx = binX(i), by = binY(i);
        if (available(topsAt[i + 6])) {
            int id = BINS + i, dx = bx + (bx < x ? -1 : 1) * t->flow * t->flow;
            if (i + 6 == t->sel) {
                int down = (p == TOPPING && t->pos && (keys & X)) || (p == PLACE && t->drop > 5);
                int art = BIN_ACTIVE + 4 * i + (down ? 3 : min(2, t->selectionAge));
                int w = images[id].w, h = images[art].h * w / images[art].w;
                scaled(art, dx, by + (images[id].h - h) / 2, w, h);
                focusMark(dx, by - 26);
            } else
                center(id, dx, by);
        }
    }
    cup(t, x, handheld ? 221 : 207);
    returnDispenser(t, x, handheld ? 221 : 207);
    if (p == PLACE) {
        for (int i = 0; i < 3; i++) {
            int v = t->choices[t->pos + i], cx = x + (i - 1) * 26;
            int cy = handheld ? 36 : 26;
            pill(cx - 11, cy - 10, 22, 20, 7, INK);
            pill(cx - 10, cy - 9, 20, 18, 6, t->cursor == i ? GOLD : WHITE);
            if (v >= 11)
                scaled(PLACED + v - 11, cx, cy, 15, 14);
            else if (i == t->cursor)
                scaled(PLACED + t->sel - 11, cx, cy, 14, 13);
            else
                pill(cx - 5, cy - 1, 10, 3, 1, INK);
            if (t->cursor == i)
                focusMark(cx, cy + 10);
        }
        title(x, handheld ? 222 : 202, 0,
              fmt("%s   Row %d/%d", tops[t->sel], t->pos / 3 + 1, o->places / 3));
        prompt("Up/Down  Pick    X  Place    Select  Next");
    } else {
        for (int i = 0; i < 7; i++) {
            int w = min(8, t->pour[t->layer][i]);
            rect(x - 49 + i * 14, handheld ? 222 : 204, 13, 9, INK);
            rect(x - 48 + i * 14, (handheld ? 230 : 212) - w, 11, w, w == 8 ? GREEN : GOLD);
        }
        drawDispenser(t, x, handheld ? 221 : 207);
        title(handheld ? 203 : 422, handheld ? 231 : 203, 3,
              fmt("%s    %d/%d", tops[t->sel], t->layer + 1, o->count));
        prompt(t->pos ? "Sweep left / right" : "Up/Down  Pick     Hold X + sweep");
    }
}
static void playView(void) {
    if (station && !transferring(jobs + active) && (handheld || station != 2))
        background(BACKGROUND + station, 0, 0);
    Ticket *t = jobs + active;
    int ready = served < taken;
    if (ready && transferring(t)) {
        if (handheld) {
            background(BACKGROUND + 2, 0, 0);
            mixScreen(NULL);
        } else
            flashMix(NULL);
        outgoingCup(t);
        if (handheld) {
            rail();
            ticket(&t->order, active);
        } else
            flashHud(t);
        return;
    }
    if (guide == 2)
        buildScreen(t);
    else if (guide == 4) {
        Ticket demo = *t;
        demo.phase = TOPPING;
        demo.mix = demo.order.mix;
        demo.syrup = demo.order.syrup;
        demo.blend = target[demo.order.blend];
        demo.scroll = 60;
        demo.layer = demo.pos = demo.sel = 0;
        topScreen(&demo);
    } else if (!station)
        orderScreen();
    else if (station == 2 && !handheld)
        flashMix(ready && destStation(t) == 2 ? t : NULL);
    else if (station == 2)
        mixScreen(ready && destStation(t) == 2 ? t : NULL);
    else if (ready && station == 1 && t->flow && t->phase == READY)
        buildScreen(t);
    else if (!ready || destStation(t) != station) {
        title(218, 104, 1, ready ? fmt("Ticket %d", active + 1) : "No orders here");
        prompt(fmt("X  Go to %s", ready ? stations[destStation(t)] : "Order"));
    } else if (station == 1)
        buildScreen(t);
    else
        topScreen(t);
    meterAward();
    if (!handheld) {
        flashHud(t);
        return;
    }
    if (holdingTicket() || (station == 3 && t->phase == SERVE)) {
        ticketRail();
        return;
    }
    rail();
    if (!station && taken < arrived)
        ticket(&jobs[taken].order, taken);
    else if (ready)
        ticket(&t->order, active);
}
