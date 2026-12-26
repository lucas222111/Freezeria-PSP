#define FREEZERIA_VERSION "Alpha 9.5"
static void versionLabel(void) {
    text(8, 255, 3, RGB(223, 221, 214), FREEZERIA_VERSION);
}
static const char *workerName(int id) {
    return id ? "Penny" : "Alberto";
}
static void checker(int y, int h) {
    for (int j = 0; j < h; j += 7)
        for (int i = 0; i < 480; i += 7) {
            int l = (((j / 7 + i / 7) & 1) ? 28 : 11);
            rect(i, y + j, 7, min(7, h - j), RGB(l, l, l));
        }
}
static void bottomHint(const char *s) {
    draw(CHECKER, 0, 240);
    mid(240, 249, 0, WHITE, s);
}
static void menuBG(void) {
    if (!reuseScene(BG_MENU)) {
        blit(MENU_GLOW, 0, 0, 480, 272, 0);
        storeScene(BG_MENU);
    }
}
static void green(int x, int y, int w, const char *s, int selected) {
    if (selected)
        focusMark(x - w / 2 - 9, y - 4);
    scaled(GREENTAB, x, y, w, 26);
    title(x, y - 10, width(1, s) > w - 12 ? 0 : 1, s);
}
static void titleView(void) {
    /* The splash uses an island panorama masked between the two checker bands. */
    background(PANORAMA, 0, 1);
    checker(0, 42);
    checker(202, 70);
    mid(50, 0, 3, WHITE, "Developed by");
    draw(FLIP, 9, 11);
    center(muted ? SOUND_OFF : SOUND_ON, 456, 22);
    int logoY = 99 + wave(31) / 10;
    center(LOGO, 240, logoY);
    titleShine(logoY - 52);
    center(START_BUTTON, 240, 207);
    mid(236, 193, 2, RGB(115, 36, 19), "Play");
    for (int i = 0; i < 7; i++)
        rect(272 + i, 201 + i, 1, 14 - 2 * i, RGB(115, 36, 19));
    for (int i = 0; i < 3; i++) {
        int x = 144 + i * 96;
        scaled(START_BUTTON, x, 238, 90, 20);
        mid(x, 230, 3, RGB(112, 43, 22),
            i == 0     ? "High scores"
            : i == 1   ? "Credits"
            : handheld ? "Handheld"
                       : "Flash");
    }
    if (menu == 0)
        focusMark(240, 179 - wave(15) / 5);
    else
        focusMark(144 + (menu - 1) * 96, 219);
    versionLabel();
    mid(240, 255, 3, WHITE, "X  Select      Triangle  Layout      Select  Sound");
}
static void fileView(void) {
    menuBG();
    title(240, 7, 2, state == CHOOSE ? "Choose a character" : "Select a save slot");
    int choose = state == CHOOSE;
    for (int i = 0; i < (choose ? 2 : 3); i++) {
        int x = choose ? 153 + 174 * i : 91 + 149 * i;
        if (choose)
            x += chooseMove[min(frame, 13)][i];
        Career *s = saves + i;
        int activeSlot = choose ? menu == i : slot == i;
        int y = activeSlot ? 39 : 46;
        draw(PARCHMENT, x - 60, y);
        if (activeSlot)
            focusMark(x, y - 9);
        mid(x, y + 9, 1, RGB(217, 122, 124), choose ? workerName(i) : fmt("Save slot %d", i + 1));
        if (choose || s->day) {
            int h = choose ? 118 : 85;
            worker(choose ? i : s->worker, choose ? 0 : s->hat, 551 + tick % 10, x,
                   y + (choose ? 160 : 140), h);
            if (!choose) {
                mid(x, y + 28, 1, INK, workerName(s->worker));
                mid(x, y + 143, 3, INK, fmt("Day %d   Rank %d", s->day, rankOf(s->points)));
                center(DELETE_SLOT, x + 51, y + 7);
            }
        } else
            mid(x, y + 36, 1, RGB(95, 95, 95), "Empty slot");
        center((choose || s->day) ? SELECT_GAME : NEW_GAME, x, y + 174);
    }
    bottomHint(choose ? "Left / Right   Choose      X   Select      Circle   Back"
                      : "X   Open      Triangle   Erase      Circle   Back");
}
#include "shop.h"
static void bookView(void) {
    menuBG();
    int id = workerCustomer(bookIndex);
    Recipe r = recipes[id];
    title(240, 4, 1, "Customers");
    idle(id, 84, 195, 145);
    center(PREV, 49, 220);
    center(NEXT, 119, 220);
    draw(PARCHMENT, 164, 35);
    mid(224, 45, width(1, r.name) > 112 ? 0 : 1, INK, r.name);
    mid(224, 70, 0, INK, fmt("%d visits", save.visits[id]));
    stars(184, 102, save.stars[id]);
    const char *awards[] = {"No award", "Bronze", "Silver", "Gold"};
    if (save.stars[id] >= 5)
        scaled(SEALS + save.stars[id] / 5 - 1, 224, 136, 34, 34);
    else
        mid(224, 125, 1, GREEN, awards[0]);
    mid(224, 153, 3, INK,
        save.first[id]             ? fmt("First visit   Day %d", save.first[id])
        : save.visits[id]          ? "Returning guest"
        : unlockedGuest(bookIndex) ? "New customer"
                                   : "Not unlocked");
    mid(224, 178, 3, INK, id == 0 ? "Food critic" : id < 7 ? "Closer" : "Customer");
    mid(224, 201, 3, INK, fmt("Badges %d / 80", countMedals()));
    oldRank = rank();
    adaptOrder(&r, id);
    if (id)
        flashTicket(&r, bookIndex);
    else
        title(415, 85, 0, "Varies");
    bottomHint("Left / Right   Customer       Up / Down   Skip nine       Circle   Back");
}
static void rankCards(int summary) {
    int points = 0;
    for (int i = 0; i < 4; i++)
        points += dayScores[i];
    if (!reuseScene(BG_RANK)) {
        blit(MENU_GLOW, 0, 0, 480, 272, 0);
        blit(PANORAMA, 0, 0, 480, 161, 0);
        rect(0, 91, 480, 60, RGB(63, 219, 202));
        storeScene(BG_RANK);
    }
    int slideIn = summary ? max(0, 15 - frame) : 0;
    if (slideIn) {
        center(RANK_CARD, 87 - slideIn * 11, 131);
        center(PAY_CARD, 393 + slideIn * 11, 131);
        worker(save.worker, save.hat, 45 + frame, 240, 163, 120);
        title(240, 3, 2, fmt("Day %d complete", save.day - 1));
        return;
    }
    center(RANK_CARD, 87, 131);
    center(PAY_CARD, 393, 131);
    mid(87, 48, 3, INK, "Today's points");
    mid(87, 61, 1, RED, fmt("%d", summary ? dayPoints * min(frame - 15, 25) / 25 : 0));
    mid(87, 77, 3, INK, "Total points");
    mid(87, 88, 1, RED, fmt("%d", save.points));
    mid(87, 145, 2, RED, fmt("%d", rank()));
    mid(87, 182, 0, RED, ranks[rank()]);
    int gap = 75 * rank() * (rank() + 3) - save.points;
    mid(87, 206, 3, INK, rank() == 47 ? "Maximum rank" : fmt("Next rank  %d pts", gap));
    mid(393, 48, 3, INK, "Today's tips");
    mid(393, 59, 1, GREEN, cash(summary ? dayTips * min(frame - 15, 25) / 25 : 0));
    mid(393, 75, 3, INK, "Total tips");
    mid(393, 88, 1, GREEN, cash(save.earned));
    mid(393, 175, 3, INK, fmt("Balance   %s", cash(save.money)));
    mid(393, 201, 3, GREEN,
        summary && payday ? fmt("Payday   %s", cash(payday))
                          : fmt("Payday in %d days", 7 - (save.day - 1) % 7));
    title(240, 3, 2, summary ? fmt("Day %d complete", save.day - 1) : fmt("Day %d", save.day));
    if (!summary) {
        worker(save.worker, save.hat, 45 + tick % 139, 240, 120, 86);
        const char *actions[] = {"Start day", "Shop", "Customers", "Decorate", "Badges", "Help"};
        for (int j = 0; j < 6; j++)
            green(240, 134 + j * 22, 126, actions[j], j == menu);
        if (ribbonActive())
            center(RIBBON, 304, 63);
        mid(87, 239, 3, WHITE, fmt("%d / 80 badges", countMedals()));
        mid(393, 239, 3, WHITE, "Circle   Files");
        versionLabel();
    } else {
        int sum = serviceQuality();
        int pose = rank() != oldRank ? 420 + min(frame - 15, 25)
                   : sum >= 90       ? 253 + min(frame - 15, 33)
                   : sum >= 70       ? 287 + min(frame - 15, 57)
                                     : 345 + min(frame - 15, 74);
        worker(save.worker, save.hat, pose, 240, 129, 90);
        pill(172, 130, 136, 104, 14, WHITE);
        mid(240, 131, 2, INK, fmt("%d%%", sum));
        for (int i = 0; i < 4; i++)
            mid(240, 157 + i * 18, 3, colors[i],
                fmt("%s %d%%", i ? stations[i] : "Wait", dayScores[i] / total));
        if (rank() != oldRank)
            awardBurst(frame - 27, 87, 147);
        center(CONTINUE_GAME, 412, 253);
        mid(171, 245, 0, WHITE,
            saveError           ? "Save failed"
            : rank() != oldRank ? fmt("Rank up!   %s", ranks[rank()])
                                : "Game saved");
    }
}
static void giveOrder(void) {
    Ticket *t = jobs + active;
    if (!cupCached) {
        // Downsample just once. Keep coverage for fine garnishes and the glass rim.
        rect(101, 0, 102, 210, 0);
        cup(t, 152, 209);
        for (int j = 0; j < 70; j++)
            for (int i = 0; i < 34; i++) {
                unsigned r = 0, g = 0, b = 0, n = 0;
                for (int k = 0; k < 9; k++) {
                    Color c = screen[j * 3 + k / 3][101 + i * 3 + k % 3];
                    if (!c)
                        continue;
                    r += c & 255;
                    g += (c >> 8) & 255;
                    b += (c >> 16) & 255;
                    n++;
                }
                servedCup[j][i] =
                    n ? (r / n) | ((g / n) << 8) | ((b / n) << 16) | ((n * 255 / 9) << 24) : 0;
            }
        cupCached = 1;
    }
    lobby(0);
    int react = reactionTime(t), tip = tipTime(t), reveal = resultTime(t, AS_waitLookMax);
    int reaction = t->avg >= 90   ? Guest_overjoyed
                   : t->avg >= 80 ? Guest_happy
                   : t->avg >= 70 ? Guest_decent
                   : t->avg >= 60 ? Guest_worried
                   : t->avg >= 50 ? Guest_upset
                                  : Guest_pissed;
    // customerMC stops at 480. Pose 481 is a separate publicity pose.
    int end = t->avg >= 90   ? 480
              : t->avg >= 80 ? 528
              : t->avg >= 70 ? 588
              : t->avg >= 60 ? 666
              : t->avg >= 50 ? 761
                             : 816;
    actor(t->id, frame < react ? Guest_look + min(59, frame) : min(end, reaction + frame - react), 243,
          224, 187);
    serveCounter();
    int turn = turnTime(t);
    int pose = served == total && frame >= turn ? Worker_turnaround + min(25, frame - turn)
                                                : Worker_giveorder + min(11, frame);
    worker(save.worker, save.hat, pose, 58, 295, 179);
    if (t->id == 0 && t->avg >= 80 && frame >= react)
        ribbonView(frame - react);
    title(230, 178, 1, t->order.name);
    int scoreStars = frame < react ? t->before : save.stars[t->id];
    scoreStarsView(t, react, scoreStars);
    // Draw coins behind the score balloons, ending at the mouth of the jar.
    int coins = tipCoins(t), age = frame - tipImpact(t);
    if (coins && frame >= tip && age < 0) {
        int f = (frame - tip) * 26 / resultTime(t, AS_waitTipMax);
        const short *row = tipDrops[(coins - 1) * 26 + f];
        for (int i = 0; i < 5; i++, row += 2)
            if (row[1])
                scaled(FLIP_COIN + (f + i * 2) % 6, 338 + row[0], row[1], 16, 17);
    }
    if (frame >= reveal) {
        int at = min(38, (frame - reveal) * 30 / resultTime(t, AS_waitBubblesMax));
        for (int i = 0; i < 4; i++) {
            int rise = scoreMotion[at][i];
            if (rise >= 52)
                continue;
            int x = 304 + i * 43, y = 56 + rise;
            center(CIRCLES + i, x, y);
            mid(x, y - 11, 3, WHITE, fmt("%d%%", t->score[i]));
            title(x, y + 24, 3, i ? stations[i] : "Wait");
        }
    }
    if (frame >= tip) {
        if (age >= 0) {
            const short *burst = tipBurst[min(age + 1, 46)];
            int x = 402 + burst[1], y = 123 + burst[2], size = burst[0];
            if (t->tip && size)
                scaled(BONUS_SHAPE, x, y, size * 86 / 100, size * 53 / 100);
            if (!t->tip || size >= 70)
                title(402, y - 11, 1, cash(t->tip));
        }
        if (t->before / 5 < scoreStars / 5)
            title(238, 36, 1, scoreStars == 5 ? "Bronze!" : scoreStars == 10 ? "Silver!" : "Gold!");
    }
    if (frame >= react)
        title(242, 222, 0, fmt("%d points", t->points));
    if (frame >= react && scoreStars / 5 > t->before / 5) {
        medalView(scoreStars / 5, frame - react);
    }
    if (frame >= react) {
        if (t->avg == 100) {
            int f = min(31, frame - react);
            draw(SPARKS + f, 73 + perfectOffset[f][0], 18 + perfectOffset[f][1]);
        } else
            title(112, 40, 2, fmt("%d%%", t->avg));
    }
    flashBottom(1);
    center(CONTINUE_GAME, 419, 254);
}

// Only one 48 KiB surface is needed even when display frames are skipped.
static void reportSundae(int cue, int x) {
    enum { width = 123, height = 199 };
    static uint16_t glass[width * height];
    static int shown = 13;
    int next = clip(cue, 14, 140);
    if (next < shown) {
        memset(glass, 0, sizeof(glass));
        shown = 13;
    }
    while (shown < next) {
        Image a = images[DAY_GLASS + (++shown - 14)];
        const uint16_t *p = (const uint16_t *)(pack + a.offset);
        for (int i = 0; i + 2 <= a.w;) {
            int at = p[i++], n = p[i++];
            if (at + n > width * height || i + n > a.w)
                break;
            memcpy(glass + at, p + i, n * sizeof(*glass));
            i += n;
        }
    }
    int left = x - width / 2;
    int bound = min(width, 480 - left);
    for (int j = 0; j < height; j++) {
        Color *out = screen[26 + j];
        for (int i = max(0, -left); i < bound; i++) {
            unsigned z = glass[j * width + i], alpha = z >> 12;
            if (!alpha)
                continue;
            Color c = expand4444(z);
            out[left + i] = alpha == 15 ? c : blend(out[left + i], c, alpha * 17);
        }
    }
}
static void reportView(void) {
    if (!reuseScene(BG_REPORT)) {
        rect(0, 0, 480, 272, INK);
        blit(DAY_BACK, 0, 38, 480, 187, 0);
        storeScene(BG_REPORT);
    }
    int sum = serviceQuality();
    int pose = frame < 100 ? 45 + frame
               : sum >= 90 ? 253 + min(33, frame - 100)
               : sum >= 70 ? 287 + min(57, frame - 100)
                           : 345 + min(74, frame - 100);
    worker(save.worker, save.hat, pose, 141, 222, -158);
    const short *motion = reportMotion[min(frame, 190)];
    int x = 313 + motion[0];
    reportSundae(frame + 1, x);
    if (motion[1])
        mid(x, 185, 3, INK, fmt("Customers  %d", total));
    for (int i = 0; i < 4; i++)
        if (motion[1] >= i + 2)
            mid(x, 173 - 12 * i, 3, colors[i],
                fmt("%s  %d%%", i ? stations[i] : "Wait", dayScores[i] / total));
    if (motion[1] >= 6)
        title(x, 111 + motion[2], 2, fmt("%d%%", sum));
    checker(0, 28);
    checker(226, 46);
    title(240, 3, 1, fmt("Day %d", save.day - 1));
    center(CONTINUE_GAME, 409, 249);
}
static void dayOpening(void) {
    background(BEACH, 0, 0);
    const short *m = morning[min(112, frame)];
    for (int i = 0; i < 9; i += 3)
        center(GULL + (frame + i * 7) % 61, m[i], m[i + 1]);
    center(FRONDS + frame / 3 % 12, 269, 84);
    center(FLAGS + frame % 16, 86, 43);
    center(FLAGS + (frame + 7) % 16, 207, 47);
    center(OPEN_BOARD, 308, 169);
    for (int k = 0; k < 3; k++)
        center(SURF + k, 346 + 16 * k, 136 - k * 5);
    center(OPEN_LIGHT + (frame > 41), 79, 137);
    center(OPEN_LIGHT + (frame > 45), 201, 132);
    worker(save.worker, save.hat, 185 + min(frame, 67), m[9], m[10], m[11]);
    int visitors[] = {11, 10, 8};
    for (int k = 0; k < 3; k++) {
        int off = 12 + k * 3;
        if (!m[off + 2])
            continue;
        int pose = k == 1 && frame > 68 ? 45 : 10 + frame % 30;
        actor(visitors[k], pose, m[off], m[off + 1], m[off + 2]);
    }
    int y = 198 + daySlider[min(frame, 61)][0];
    draw(SIGN_DAY, 162, y);
    rect(198, y + 21, 85, 46, screen[min(271, y + 65)][240]);
    mid(240, y + 30, 2, INK, fmt("%d", save.day));
}
