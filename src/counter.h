/* The order slip reads from bottom to top, with one stripe per topping. */
static void strip(int v, int x, int y) {
    if (v < 6) {
        center(RIBBONS + v, x, y);
        if (v < 2) {
            scaled(v ? CREAM_BROWN : CREAM, x, y, 13, 13);
        } else {
            pill(x - 5, y - 5, 10, 10, 5, sauces[v]);
            pill(x - 2, y - 4, 3, 3, 1, WHITE);
        }
    } else {
        for (int i = -4; i <= 4; i++)
            center(BITS + v - 6, x + i * 8, y + (i % 2) * 2);
        pill(x - 9, y - 9, 18, 18, 9, INK);
        pill(x - 8, y - 8, 16, 16, 8, WHITE);
        scaled(TOP + v, x, y, 15, 10);
    }
}
static void ticket(Recipe *o, int index) {
    int x = 438;
    rect(402, 37, 78, 190, RGB(40, 33, 32));
    rect(400, 35, 76, 190, RGB(19, 13, 19));
    rect(402, 37, 72, 186, WHITE);
    int rows = o->count + o->places / 3;
    int spacing = rows > 5 ? 17 : 21;
    for (int j = 0; j < 5; j += 2)
        rect(402, 163 - (j + 1) * spacing, 72, spacing, RGB(255, 216, 219));
    mid(x + 23, 35, index >= 9 ? 1 : 2, RGB(193, 107, 104), fmt("%d", index + 1));
    for (int i = 0; i < o->count; i++)
        strip(o->top[i], x, 162 - i * spacing - spacing / 2);
    for (int i = 0; i < o->places; i++)
        if (o->place[i] >= 0) {
            int v = PLACED + o->place[i] - 11;
            scaled(v, x + (i % 3 - 1) * 23, 162 - (o->count + i / 3) * spacing - spacing / 2,
                   images[v].w * spacing / 22, images[v].h * spacing / 22);
        }
    pill(x - 35, 164, 34, 34, 17, INK);
    pill(x + 1, 164, 34, 34, 17, INK);
    center(CIRCLE_ICON + o->mix, x - 18, 181);
    center(CIRCLE_ICON + 8 + o->syrup, x + 18, 181);
    mid(411, 199, 1, RGB(193, 107, 104), o->size == 0 ? "S" : o->size == 1 ? "M" : "L");
    for (int i = 0; i < 4; i++) {
        rect(420 + i * 13, 202, 14, 13, RGB(196, 131, 137));
        rect(421 + i * 13, 203, 12, 11,
             i <= o->blend ? i == 0   ? RGB(249, 199, 252)
                             : i == 1 ? VIOLET
                                      : BLUE
                           : WHITE);
    }
    center(SWIRL + o->blend, 433 + 13 * o->blend, 208);
}
static void rail(void) {
    draw(RAIL, 0, 0);
    int count = taken - served;
    for (int i = 0, k = 0; i < taken; i++) {
        Ticket *j = jobs + i;
        if (j->phase == DONE)
            continue;
        int x = 240 + (2 * k++ - count + 1) * 9, y = i == active ? 5 : 0;
        rect(x - 8, 0, 17, 32 + y, INK);
        rect(x - 7, 0, 15, 30 + y, WHITE);
        mid(x, y, 3, RED, fmt("%d", i + 1));
        rect(x - 7, 14 + y, 15, 5, RGB(252, 210, 219));
        for (int n = 0; n < j->order.count; n++)
            rect(x - 4, y + 13 + 2 * n, 9, 1, INK);
        scaled(MIXIN + j->order.mix, x - 3, y + 24, 6, 6);
        scaled(SYRUP + j->order.syrup, x + 4, y + 24, 6, 6);
        if (i == active) {
            for (int r = 0; r < 7; r++)
                rect(x - 6 + r, 0 + r, 13 - 2 * r, 1, INK);
        }
    }
    if (arrived > taken && station != 0) {
        pill(68, 2, 23, 20, 10, RED);
        title(79, 3, 1, fmt("%d", arrived - taken));
    }
    if (muted)
        rect(322, 5, 19, 3, RED);
}
static void prompt(const char *hint) {
    if (guide)
        return;
    if (!handheld) {
        if (hint && station != 2) {
            if (station == 0)
                title(210, 225, 0, hint);
            else if (station == 3)
                title(jobs[active].phase == SERVE ? 221 : 179, 216, 3,
                      jobs[active].phase == PLACE   ? "X Place   Select Next"
                      : jobs[active].phase == SERVE ? "X  Serve"
                                                    : "Hold X + sweep");
            else
                title(210, 218, 3, hint);
        }
        return;
    }
    int left = (station + 3) % 4, right = (station + 1) % 4;
    if (station != 2) {
        int y = 248;
        draw(BOTTOM + left, -3, y - 7);
        draw(BOTTOM + right, 397, y - 7);
        rect(80, 264, 320, 8, INK);
        for (int i = 0; i < 4; i++) {
            int x = 132 + i * 72;
            pill(x - 6, 260, 12, 12, 6, i == station ? WHITE : INK);
            pill(x - 4, 262, 8, 8, 4, colors[i]);
        }
    }
    if (hint)
        title(240, station == 2 ? 232 : 244, 0, hint);
}
static void focusMark(int x, int y) {
    for (int i = 0; i < 9; i++)
        rect(x - 9 + i, y + i, 19 - 2 * i, 1, INK);
    for (int i = 0; i < 6; i++)
        rect(x - 6 + i, y + 1 + i, 13 - 2 * i, 1, GOLD);
}
#include "mixing.h"
#include "filling.h"
static void drink(Ticket *t, int x, int y, int mixer) {
    int h = heights[t->size], w = 68;
    if (mixer) {
        // Preserve the three glass aspect ratios within the spindle clearance.
        w = 54;
        h = (images[GLASS + t->size].h * w + 34) / 68;
    }
    int top = y - h;
    scaled(GLASS + t->size, x, top + h / 2, w, h);
    if (t->phase <= POUR)
        return;
    int mixing = t->phase >= MIXING || t->scroll;
    const Color *texture = mixing ? mixTexture(t) : NULL;
    int columns[69];
    if (mixing)
        mixColumns(columns + 34, w, t->scroll);
    int baseHeight = pouredBase(t, h);
    int depth = mixDepth(t, h, baseHeight);
    if (!mixing && !baseHeight)
        return;
    int fill = y - 6 - baseHeight - depth;
    if (mixing) {
        int targetFill = max(top + 4, top + (mixer ? 16 : 8) - t->fillOffset / 2);
        if (mixer) {
            int rise = clip(t->scroll, 0, 60);
            fill += (targetFill - fill) * rise / 60;
        } else
            fill = targetFill;
    }
    fill = clip(fill, top + 4, y - 8);
    Color milk = RGB(243, 241, 237);
    if (mixer && t->phase == MIXING && !t->returningCup && !(lifting && t == jobs + active)) {
        int reach = clip(fill - top - 4, 0, max(0, 6 - t->flow) * 9);
        rect(x - 1, top + 4, 3, reach, RGB(89, 76, 74));
        rect(x, top + 4, 1, reach, WHITE);
    }
    /* The build layer sinks behind the incoming blend for the first 20 ticks. */
    int layerVisible = depth && (!mixing || t->scroll < 20);
    int layerTop = fill + (mixing ? 3 * t->scroll / 4 : 0);
    Image mixImage = images[LAYER + t->mix];
    const uint16_t *layer = layerVisible ? (const uint16_t *)(pack + mixImage.offset) : NULL;
    int rim = 0;
    /* Taper the fill along the two cup walls, keeping the clear lip visible. */
    for (int j = fill; j < y - 6; j++) {
        int hw = w / 2 - 3 - ((j - top) * (mixer ? 9 : 12) + h / 2) / h;
        if (j == fill)
            rim = hw;
        if (j >= y - 9)
            hw -= (j - y + 10) * (j - y + 10) / 2;
        int row = max(0, TILE_SIDE - (y - j) * 60 / w);
        const Color *line = texture ? texture + row * TILE_SIDE : NULL;
        for (int i = max(-hw, -x); i <= min(hw, 479 - x); i++) {
            int d = abs(i) * 32 / hw;
            int shadow = (d * d) / 13 + 7;
            Color base = line && columns[34 + i] >= 0 ? line[columns[34 + i]] : milk;
            if (layer && (!line || columns[34 + i] < 0) && j >= layerTop && j < layerTop + depth) {
                int u = i + mixImage.w / 2;
                Color piece = expand4444(layer[(j - layerTop) * mixImage.w + u]);
                unsigned opacity = (piece >> 24) * (20 - min(t->scroll, 20)) / 20;
                base = blend(base, piece, opacity);
            }
            Color c = blend(base, RGB(91, 54, 59), shadow);
            c = blend(c, WHITE, max(0, 50 - abs(i + 5) * 4));
            if (i > hw / 2 && i < hw / 2 + 5)
                c = blend(c, WHITE, 83);
            if (i < 0 && i > -hw + 1 && i < -hw + 5)
                c = blend(c, WHITE, 52);
            screen[j][x + i] = c;
        }
    }
    if (mixing || depth) {
        /* Keep the top edge the same color as the moving syrup. */
        for (int i = max(-rim + 1, -x); i < min(rim, 480 - x); i++) {
            Color c = screen[fill][x + i];
            screen[fill - 1][x + i] = blend(c, WHITE, 45);
            if (abs(i) < rim - 4)
                screen[fill - 2][x + i] = blend(c, WHITE, 76);
        }
    } else {
        pill(x - rim + 1, fill - 2, rim * 2 - 1, 5, 2, blend(milk, WHITE, 44));
    }
    if ((t->phase == READY && (!t->flow || mixer) && !mixing) ||
        (mixer && t->phase == MIXING && t->scroll < 10)) {
        int id = SQUIRT + t->syrup * 24 + 23;
        buildSlice(id, x, fill + 6 - images[id].h, fill - 4, fill + 7);
    }
}
static void mixerCup(int index, int k) {
    int x = motorX(k), y = motorY();
    if (index < 0 || (lifting && index == active))
        return;
    Ticket *v = jobs + index;
    int f = max(v->returningCup, v->flow - 6);
    if (f && v->originX && (v->originX != x || v->originY != y)) {
        x += (v->originX - x) * f * f / 36;
        y += (v->originY - y) * f * f / 36 - f * (6 - f);
    }
    drink(v, x, y, 1);
}
static void selectedHolder(int x) {
    // Flash tutorial pointer, outlined against the chrome.
    int y = motorY() + 17;
    blit(GUIDE_ARROW, x - 34, y - 6, 18, 13, INK);
    scaled(GUIDE_ARROW, x - 25, y, 14, 9);
}
static void looseCup(Ticket *t) {
    if (lifting && t) {
        int x, y;
        liftedPosition(mixerDrop(), &x, &y);
        drink(t, x, y, 1);
    } else {
        Ticket *waiting = t && t->phase == READY ? t : NULL;
        for (int i = 0; !waiting && i < taken; i++)
            if (jobs[i].phase == READY && !jobs[i].flow)
                waiting = jobs + i;
        if (waiting) {
            int f = waiting->returningCup, x = beltX(waiting), y = beltY();
            drink(waiting, x + (waiting->originX - x) * f * f / 36,
                  y + (waiting->originY - y) * f * f / 36, 1);
        }
    }
}
static void outgoingCup(Ticket *t) {
    int f = 12 - t->flow;
    int x = t->originX + (coasterX() - t->originX) * f * f / 36;
    int y = t->originY + (222 - t->originY) * f / 6 - f * (6 - f);
    drink(t, x, y, 1);
}
#include "topping_draw.h"
static void cup(Ticket *t, int x, int y) {
    int h = heights[t->size], rim = y - h + 6;
    drink(t, x, y, 0);

    if (t->phase < TOPPING)
        return;
    if (t->phase == SERVE) {
        const short *pose = spoonMotion[t->size][t->spoonAge];
        center(SERVING_SPOON + pose[2], x + 12 + pose[0], rim - 31 + pose[1]);
    }
    drawToppings(t, x, rim);
}
