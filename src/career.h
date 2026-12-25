/* Item IDs match GameData.furniItems. A grid cell stores an anchor ID + 1. */
static int waitBonus, bonus[37], activities[24], activityCount;
static int ribbonActive(void) {
    return save.ribbon && save.day <= save.ribbon + 3;
}
static int inFamily(int i) {
    return i == 35 || i == 39 || i == 42 || i == 49;
}
static int unlockedGuest(int i) {
    static const int debut[] = {1, 4, 5, 7, 12, 15};
    if (save.visits[workerCustomer(i)])
        return 1;
    if (i < 13)
        return 1;
    if (i < 18)
        return save.day >= 3 + i - 13;
    if (i < 24)
        return save.day > 1 && rank() >= debut[i - 18];
    if (i < 53)
        return rank() >= i - 6;
    for (int j = 7; j < 53; j++)
        if (save.stars[workerCustomer(j)] < 15)
            return 0;
    return 1;
}
static void advanceReveal(void) {
    if (revealIndex < min(oldRank + 1, 21) && save.day > 1) {
        revealIndex++;
        save.discovered = revealIndex;
        go(REVEAL);
        sound(GETSTAR);
    } else if (firstGuest >= 0 && save.day > 1 && revealIndex != 100) {
        revealIndex = 100;
        go(REVEAL);
        sound(HAPPY);
    } else
        go(PLAY);
}
static void nextAward(void) {
    if (newIndex < newCount) {
        focus = newBadges[newIndex++];
        go(AWARDS);
        sound(GETSTAR);
    } else {
        go(HUB);
        newIndex = newCount = 0;
    }
}
static int used(int i) {
    if (i >= 72)
        return i == save.wall || i == save.floor;
    int n = 0;
    for (int j = 0; j < 160; j++)
        n += save.layout[j] == i + 1;
    return n;
}
static int activity(int i) {
    if (i == 30 || i == 39 || i == 56)
        return 991;
    if (i == 32 || i == 45 || i == 48)
        return 1294;
    if (i == 33 || i == 44 || i == 54)
        return 1253;
    if (i >= 34 && i <= 36)
        return 1618;
    if (i == 47 || (i >= 66 && i <= 71))
        return 817;
    return 0;
}
static void roomEffects(void) {
    waitBonus = save.hat ? save.hat + 1 : 0;
    memset(bonus, 0, sizeof(bonus));
    activeMusic = activityCount = 0;
    for (int j = 0; j < 160; j++) {
        int i = save.layout[j] - 1;
        if (i < 0)
            continue;
        waitBonus += decor[i].wait;
        if (decor[i].bonus >= 0)
            bonus[decor[i].bonus] = 1;
        if (activity(i) && activityCount < 24)
            activities[activityCount++] = j;
        if (i == 33 || i == 44 || i == 54)
            activeMusic = i == 44 ? 30 : i == 33 ? 31 : 32;
    }
}
/* CustomerManager.getBonusesWithinRange associates line positions with adjacent tiles.
   Once a customer picks an object it is occupied for that variation's duration. */
static void beginActivity(int index, int place) {
    Ticket *t = jobs + index;
    static const int ranges[][2] = {{0, 2}, {3, 5}, {5, 8}, {7, 10}, {10, 12}, {13, 15}};
    static const int clips[][5] = {
        {Guest_chewgum1, Guest_chewgum2, Guest_chewgum3, Guest_chewgum4, Guest_watchtv},
        {Guest_readpaper1, Guest_readpaper2, Guest_readpaper3, Guest_readpaper4, Guest_oldplaygame},
        {Guest_dance1, Guest_dance2, Guest_dance3, Guest_dance4, Guest_drinkcoffee1},
        {Guest_drinkcoffee1, Guest_drinkcoffee2, Guest_drinkcoffee3, Guest_drinkcoffee4, Guest_look},
        {Guest_playgame1, Guest_playgame2, Guest_playgame3, Guest_playgame4, 1708}};
    if (place >= 6)
        return;
    int options[24], n = 0;
    for (int a = 0; a < activityCount; a++) {
        int at = activities[a], item = save.layout[at] - 1, col = at % 16;
        int start = activity(item);
        if (col > ranges[place][1] || col + decor[item].w <= ranges[place][0])
            continue;
        if (index < taken ? at >= 128
                          : at < 128 || start == Guest_playgame1 || start == Guest_readpaper1)
            continue;
        int freeSpot = 1;
        for (int j = 0; j < arrived; j++)
            if (jobs[j].seat == at && jobs[j].phase != DONE)
                freeSpot = 0;
        if (freeSpot)
            options[n++] = at;
    }
    if (!n)
        return;
    t->seat = options[(tick + index * 3) % n];
    int start = activity(save.layout[t->seat] - 1), k = 0;
    while (k < 4 && clips[k][0] != start)
        k++;
    int variation = (index + tick + t->still / 300) % 4;
    t->activityStart = clips[k][variation];
    t->activityLength = clips[k][variation + 1] - t->activityStart;
    t->activityTime = t->activityLength;
}
static void evaluateBadges(void) {
    int *p = save.progress;
    for (int i = 0; i < 5; i++)
        p[i] = rank();
    for (int i = 5; i <= 14; i++)
        p[i] = 0;
    for (int i = 29; i <= 32; i++)
        p[i] = 0;
    for (int i = 0; i < 102; i++) {
        if (i != 72 && i != 91)
            p[5] += save.stock[i];
        if (i < 72)
            p[i < 27 ? 6 : 7] += save.stock[i];
    }
    for (int i = 1; i <= 7; i++) {
        p[8] += owns(i);
        p[9] += owns(8 + i);
    }
    for (int i = 0; i < 54; i++) {
        int id = workerCustomer(i), level = save.stars[id] / 5;
        p[10] += level >= 1;
        p[11] += level >= 1;
        p[12] += level >= 2;
        p[13] += level >= 3;
        p[14] += level >= 3;
        if (!save.visits[id])
            continue;
        p[29] += inFamily(id);
        p[30] += id == 32 || id == 43 || id == 14 || id == 37 || id == 48;
        p[31] += id < 7;
        p[32]++;
    }
    const int *groups[] = {syrupsAt, sizesAt, mixesAt, topsAt};
    for (int k = 0; k < 4; k++) {
        p[35 + k] = 0;
        for (int j = 0; j < badges[35 + k].goal; j++)
            p[35 + k] += groups[k][j] < 13 + min(20, rank()) - (save.day == 1);
    }
    for (int i = 0; i < 80; i++)
        if (!medal(i) && p[i] >= badges[i].goal) {
            save.earnedBadge[i] = 1;
            save.money += badges[i].money;
            if (newCount < 80)
                newBadges[newCount++] = i;
        }
}
static void recordOrder(Ticket *t) {
    for (int i = 0; i < 4; i++)
        save.progress[20 + i] += t->score[(i + 1) % 4] == 100;
    save.progress[24] = save.perfect;
    if (save.hat)
        save.progress[38 + save.hat]++;
    int usedHere[33] = {0};
    usedHere[sizesAt[t->size]] = usedHere[mixesAt[t->mix]] = usedHere[syrupsAt[t->syrup]] = 1;
    for (int j = 0; j < t->layer; j++)
        usedHere[topsAt[t->chosen[j]]] = 1;
    for (int j = 0; j < 6; j++)
        if (t->choices[j] >= 11)
            usedHere[topsAt[t->choices[j]]] = 1;
    for (int i = 46; i < 80; i++)
        save.progress[i] += usedHere[badges[i].ingredient];
}
static void openEditor(void) {
    held = origin = -1;
    gridX = 7;
    gridY = 7;
    roomEffects();
    go(EDITOR);
}
static void inventory(void) {
    invCount = focus = 0;
    for (int i = 0; i < 102; i++)
        if (save.stock[i] && (i >= 72 || save.stock[i] > used(i)))
            inv[invCount++] = i;
    go(INVENTORY);
}
static int occupant(int x, int y) {
    for (int j = 0; j < 160; j++) {
        int i = save.layout[j] - 1;
        if (i < 0 || j == origin)
            continue;
        if ((unsigned)(x - j % 16) < (unsigned)decor[i].w &&
            (unsigned)(y - j / 16) < (unsigned)decor[i].h)
            return j;
    }
    return -1;
}
static int fits(void) {
    for (int y = gridY; y < gridY + decor[held].h; y++)
        for (int x = gridX; x < gridX + decor[held].w; x++)
            if (occupant(x, y) >= 0)
                return 0;
    return 1;
}
static void handleEdit(void) {
    int type = held < 0 ? -1 : decor[held].type;
    gridX = clip(move(gridX, 1), 0, 16 - (held < 0 ? 1 : decor[held].w));
    gridY = clip(move(gridY, 0), type == 1 ? 7 : 0, type == 0 ? 7 - decor[held].h : 9);
    if (pressed & O) {
        if (held >= 0) {
            held = origin = -1;
            return;
        }
        go(HUB);
        menu = 3;
        return;
    }
    if (held < 0) {
        int j = occupant(gridX, gridY);
        if (pressed & SQ) {
            inventory();
            return;
        }
        if (j >= 0 && (pressed & TRI)) {
            save.layout[j] = 0;
            roomEffects();
            persist();
            sound(DROP);
        } else if (pressed & X) {
            if (j < 0) {
                inventory();
                return;
            }
            origin = j;
            held = save.layout[j] - 1;
            gridX = j % 16;
            gridY = j / 16;
        }
    } else if (pressed & X) {
        if (!fits()) {
            toast("That space is taken");
            return;
        }
        if (origin >= 0)
            save.layout[origin] = 0;
        save.layout[gridY * 16 + gridX] = held + 1;
        held = origin = -1;
        roomEffects();
        persist();
        sound(BOING);
    }
}
static const int starts[] = {0, 0, 27, 72, 91}, counts[] = {16, 27, 45, 19, 11};
static const char *const shopTabs[] = {"Upgrades", "Posters", "Furniture", "Wallpaper", "Flooring"};
static void manageShop(void) {
    if (state == EDITOR) {
        handleEdit();
        return;
    }
    if (state == SHOP && (pressed & (SQ | TRI))) {
        category = (category + ((pressed & SQ) ? 1 : 4)) % 5;
        focus = 0;
        toastTime = 0;
        sound(CLICK);
    }
    int count = state == SHOP ? counts[category] : state == BADGES ? 80 : invCount;
    int cols = state == SHOP ? 2 : state == BADGES ? 8 : 4;
    int page = state == SHOP ? 6 : state == BADGES ? 24 : 12, pages = (count + page - 1) / page;
    if (repeat & (UP | DOWN))
        focus = (focus + ((repeat & DOWN) ? cols : count - cols) + count) % count;
    focus = cycle(focus, count, 1);
    if (pressed & (L | R))
        focus = page * ((focus / page + (pressed & R ? 1 : pages - 1)) % pages);
    if (pressed & O) {
        if (state == INVENTORY)
            go(EDITOR);
        else {
            int m = state == SHOP ? 1 : 4;
            go(HUB);
            menu = m;
        }
        return;
    }
    if (!(pressed & X) || state == BADGES)
        return;
    if (state == INVENTORY) {
        int i = inv[focus];
        go(EDITOR);
        if (i >= 72) {
            if (i < 91)
                save.wall = i;
            else
                save.floor = i;
            persist();
            sound(BOING);
        } else {
            held = i;
            origin = -1;
            gridX = 8 - decor[i].w / 2;
            gridY = i < 27 ? 2 : 7;
        }
        return;
    }
    int i = starts[category] + focus;
    int price = category ? decor[i].price : upgrades[i].price;
    if (!category && owns(i)) {
        if (i >= 9) {
            save.hat = save.hat == i - 8 ? 0 : i - 8;
            persist();
            toast(save.hat ? "Hat equipped" : "Visor equipped");
        }
        return;
    }
    if (category && i >= 72 && save.stock[i]) {
        if (i < 91)
            save.wall = i;
        else
            save.floor = i;
        persist();
        toast("On display!");
        return;
    }
    if (category && save.stock[i] == 255) {
        toast("Inventory full");
        return;
    }
    if (save.money < price) {
        toast("Keep collecting tips!");
        return;
    }
    save.money -= price;
    if (category) {
        save.stock[i]++;
        if (i >= 91)
            save.floor = i;
        else if (i >= 72)
            save.wall = i;
    } else {
        save.items |= 1 << i;
        if (i >= 9)
            save.hat = i - 8;
    }
    newCount = 0;
    evaluateBadges();
    persist();
    sound(COINS);
    toast(newCount ? fmt("%s  +%s", badges[newBadges[0]].name, cash(badges[newBadges[0]].money))
          : category && i < 72  ? "Purchased! Place it in Decorate"
          : !category && i >= 9 ? "Purchased and equipped!"
                                : "Purchased!");
    toastTime = 66;
}
