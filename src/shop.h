static void iconFit(int i, int x, int y, int w, int h) {
    int ww = min(w, images[i].w * h / images[i].h);
    scaled(i, x, y, max(1, ww), max(1, images[i].h * ww / images[i].w));
}
static void shopView(void) {
    menuBG();
    int page = focus / 6, first = starts[category];
    title(122, 0, 1, shopTabs[category]);
    center(COIN, 306, 13);
    title(382, 0, 1, cash(save.money));
    for (int n = 0; n < 6; n++) {
        int index = page * 6 + n;
        if (index >= counts[category])
            break;
        int x = 14 + n % 2 * 232, y = 26 + n / 2 * 66, i = first + index;
        draw(index == focus ? ITEM_LIT : ITEM_CARD, x, y);
        if (index == focus)
            focusMark(x + 202, y + 6);
        const char *name = category ? decor[i].name : upgrades[i].name;
        mid(x + 107, y + 1, width(0, name) > 186 ? 3 : 0, INK, name);
        if (category)
            iconFit(DECOR + i, x + 30, y + 38, 48, 39);
        else if (i >= 9)
            center(HATICON + i - 8, x + 30, y + 38);
        else if (!i)
            center(SHOP_BELL, x + 30, y + 38);
        else if (i <= 4)
            scaled(BASE + 1, x + 30, y + 38, 44, 38);
        else if (i == 8)
            scaled(MACHINE, x + 30, y + 38, 30, 40);
        else
            center(ALARMS + i - 5, x + 30, y + 38);
        int owned = category ? save.stock[i] : owns(i);
        mid(x + 87, y + 28, 0, INK, cash(category ? decor[i].price : upgrades[i].price));
        if (owned && (!category || i >= 72)) {
            const char *status = category            ? (used(i) ? "In use" : "Apply")
                                 : i < 9             ? "Purchased!"
                                 : save.hat == i - 8 ? "Wearing"
                                                     : "Wear";
            mid(x + 163, y + 30, 0, GREEN, status);
        } else {
            center(PURCHASE, x + 164, y + 37);
            if (owned)
                mid(x + 87, y + 43, 3, GREEN, fmt("Own %d", owned));
        }
    }
    title(240, 223, 0, category ? decor[first + focus].effect : upgrades[focus].effect);
    bottomHint(fmt("Square / Tri  Category     L / R  %d of %d     X  Buy or use     O  Back", page + 1,
                   (counts[category] + 5) / 6));
}
static void inventoryView(void) {
    menuBG();
    title(240, 0, 1, fmt("Inventory     %d / %d", focus / 12 + 1, (invCount + 11) / 12));
    for (int i = 0; i < 12; i++) {
        int index = focus / 12 * 12 + i;
        if (index >= invCount)
            break;
        int x = 60 + 120 * (i % 4), y = 25 + 70 * (i / 4), v = inv[index];
        pill(x - 56, y, 112, 67, 8, index == focus ? GOLD : INK);
        pill(x - 53, y + 3, 106, 61, 6, WHITE);
        iconFit(DECOR + v, x, y + 27, 78, 41);
        if (v < 72)
            text(x + 28, y + 5, 3, INK, fmt("x%d", save.stock[v] - used(v)));
        if (index == focus)
            focusMark(x - 41, y + 9);
        rect(x - 51, y + 48, 102, 15, INK);
        if (width(3, decor[v].name) <= 102)
            mid(x, y + 48, 3, WHITE, decor[v].name);
        else
            mid(x, y + 48, 3, WHITE, fmt("%.14s...", decor[v].name));
    }
    mid(240, 234, 3, WHITE, decor[inv[focus]].name);
    mid(240, 251, 0, GOLD, "L / R   Page     X   Use item     O   Lobby");
}
static void outline(int x, int y, int w, int h, int thick, Color c) {
    rect(x, y, w, thick, c);
    rect(x, y + h - thick, w, thick, c);
    rect(x, y, thick, h, c);
    rect(x + w - thick, y, thick, h, c);
}
static void editorView(void) {
    lobby(0);
    int j = occupant(gridX, gridY), i = held;
    int x = gridX, y = gridY;
    if (i < 0 && j >= 0) {
        i = save.layout[j] - 1;
        x = j % 16;
        y = j / 16;
    }
    for (int r = 0; r < 10; r++)
        for (int col = 0; col < 16; col++) {
            if (held >= 0 && ((r < 7) != (held < 27)))
                continue;
            int xx = col * 30, yy = cellY(r);
            for (int k = 0; k < 30; k += 3)
                rect(xx + k, yy, 2, 1, WHITE);
            for (int k = 0; k < (r < 7 ? 20 : 27); k += 3)
                rect(xx, yy + k, 1, 2, WHITE);
        }
    if (held >= 0)
        furnishing(i, x, y);
    int w = i < 0 ? 30 : decor[i].w * 30, h = y >= 7 ? 27 : i < 0 ? 20 : decor[i].h * 20;
    outline(x * 30, cellY(y), w, h, 3, INK);
    outline(x * 30 + 1, cellY(y) + 1, w - 2, h - 2, 2, held >= 0 ? (fits() ? GREEN : RED) : GOLD);
    rect(0, 226, 480, 46, INK);
    mid(240, 230, 0, GOLD,
        i < 0 ? fmt("Decorate Lobby     +%d wait     %s", waitBonus, cash(save.money))
              : fmt("%s    %s", decor[i].name, decor[i].effect));
    mid(240, 250, 0, WHITE,
        held >= 0 ? "D-pad  Move      X  Place      Circle  Cancel"
                  : "Square  Inventory    X  Move    Triangle  Store    Circle  Done");
}
static void badgeView(void) {
    menuBG();
    title(240, 1, 1, fmt("Badges    %d / 80", countMedals()));
    for (int j = 0; j < 24; j++) {
        int i = focus / 24 * 24 + j;
        if (i >= 80)
            break;
        int x = 48 + 55 * (j % 8), y = 49 + 46 * (j / 8);
        pill(x - 22, y - 22, 44, 44, 8, i == focus ? GOLD : medal(i) ? GREEN : RGB(92, 92, 92));
        center(BADGE + i, x, y);
        if (!medal(i))
            for (int k = y - 18; k < y + 18; k++)
                for (int q = x - 18; q < x + 18; q++)
                    screen[k][q] = blend(screen[k][q], INK, 139);
        if (i == focus)
            focusMark(x, y - 22);
    }
    title(240, 165, 1, badges[focus].name);
    mid(240, 190, 0, WHITE, badges[focus].desc);
    int goal = badges[focus].goal, n = min(goal, save.progress[focus]);
    pill(103, 212, 172, 14, 6, INK);
    pill(105, 214, 168 * n / goal, 10, 4, GREEN);
    mid(189, 211, 3, WHITE, fmt("%d / %d", n, goal));
    title(329, 210, 0, fmt("%s %s", medal(focus) ? "Earned" : "Reward", cash(badges[focus].money)));
    bottomHint(fmt("D-pad  Browse     L / R  Page %d of 4     Circle  Back", focus / 24 + 1));
}
static void unlockView(void) {
    int y = 117 + max(0, 24 - frame) * max(0, 24 - frame) / 4;
    if (state == AWARDS) {
        menuBG();
        title(240, 15, 2, "Badge earned!");
        awardBurst(frame - 19, 240, y - 10);
        scaled(BADGE + focus, 240, y - 10, 82, 82);
        title(240, 161, 1, badges[focus].name);
        mid(240, 187, 0, WHITE, badges[focus].desc);
        title(240, 207, 1, fmt("+ %s", cash(badges[focus].money)));
    } else {
        int type = state == PAYCHECK ? 2 : revealIndex == 100 ? 0 : 1;
        if (!reuseScene(BG_ANNOUNCE + type)) {
            blit(ANNOUNCE + type, 0, 0, 480, 272, 0);
            storeScene(BG_ANNOUNCE + type);
        }
        int fly = max(0, 15 - frame);
        center(ANNOUNCE_TITLE + type, 240, 31 + announceMove[min(frame, 20)][0]);
        int drop = fly * fly / 2;
        if (type == 2) {
            worker(save.worker, save.hat, 561 + min(25, frame), 240, 201, 141);
            const short *m = checkMotion[clip(frame - 12, 0, 40)];
            scaled(BONUS_SHAPE, 240, 202 + m[1], 153 * m[0] / 100, 78 * m[0] / 100);
            if (frame >= 20) {
                awardBurst(frame - 19, 240, 196);
                title(240, 184, 0, fmt("Week %d", (save.day - 1) / 7));
                title(240, 200, 1, cash(payday));
            }
        } else if (!type) {
            actor(firstGuest, 45 + frame % 277, 240, 201 - drop, 140);
            mid(240, 203, 1, INK, recipes[firstGuest].name);
        } else {
            center(UNLOCK_ICON + revealIndex - 2, 240, 139 - drop + wave(13) / 4);
            mid(240, 202, width(1, additions[revealIndex - 2]) > 155 ? 0 : 1, INK,
                additions[revealIndex - 2]);
        }
    }
    bottomHint("X   Continue");
}
