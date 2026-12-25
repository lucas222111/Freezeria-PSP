/* CustomerData.randomize uses the current day as the food critic's seed.
   The other guests use a separate bag so choosing a lineup never alters his order. */
static unsigned advanceSeed(unsigned *s) {
    int next = 16807 * (int)(*s % 127773) - 2836 * (int)(*s / 127773);
    if (next <= 0)
        next += 2147483647;
    return *s = (unsigned)next;
}
static int randomIndex(unsigned *s, int count) {
    return (int)(((uint64_t)advanceSeed(s) * count) / 2147483647u);
}
static int possible(unsigned *s, const int *choices, int n, const int *unlock) {
    int list[10], m = 0;
    for (int i = 0; i < n; i++)
        if (available(unlock[choices[i]]))
            list[m++] = choices[i];
    return list[randomIndex(s, m)];
}
static Recipe criticOrder(int day) {
    unsigned seed = day;
    Recipe o = {.name = recipes[0].name};
    o.size = possible(&seed, (int[]){0, 1, 2}, 3, sizesAt);
    o.mix = possible(&seed, (int[]){0, 2, 1, 6, 5, 7, 3, 4}, 8, mixesAt);
    o.syrup = possible(&seed, (int[]){0, 1, 2, 3, 4, 5}, 6, syrupsAt);
    advanceSeed(&seed); /* The original blend list contains only mediumblend. */
    o.blend = 1;
    o.top[0] = possible(&seed, (int[]){0, 1}, 2, topsAt);
    o.count = 2 + randomIndex(&seed, 3);
    for (int j = 1; j < o.count; j++) {
        int v;
        do {
            v = possible(&seed, (int[]){2, 4, 5, 3, 9, 7, 8, 6}, 8, topsAt);
        } while (v == o.top[j - 1]);
        o.top[j] = v;
    }
    o.places = 3;
    for (int j = 0; j < 6; j++)
        o.place[j] = -1;
    int pieces = 1 + randomIndex(&seed, 3);
    for (int j = 0; j < pieces; j++) {
        int v = possible(&seed, (int[]){11, 13, 12, 15, 14}, 5, topsAt);
        int at = pieces == 1 ? 1 : j;
        if (pieces == 2 && j == 1 && randomIndex(&seed, 2) == 0)
            at = 2;
        o.place[at] = v;
    }
    return o;
}
static int wants(int id, int ingredient) {
    const Recipe *o = &recipes[id];
    if (sizesAt[o->size] == ingredient || mixesAt[o->mix] == ingredient ||
        syrupsAt[o->syrup] == ingredient)
        return 1;
    for (int i = 0; i < o->count; i++)
        if (topsAt[o->top[i]] == ingredient)
            return 1;
    for (int i = 0; i < o->places; i++)
        if (o->place[i] >= 0 && topsAt[o->place[i]] == ingredient)
            return 1;
    return 0;
}
static void decideLineup(void) {
    firstGuest = -1;
    if (save.day == 1) {
        jobs[0].id = 11;
        jobs[1].id = 10;
        return;
    }
    int pool[47], num = 0;
    for (int i = 7; i < 54; i++)
        if (unlockedGuest(i)) {
            int id = workerCustomer(i);
            pool[num++] = id;
            if (i >= 13 && !save.visits[id])
                firstGuest = id;
        }
    unsigned seed = 1 + (unsigned)(save.day * 7919u + tick + slot * 997u) % 2147483646u;
    int fresh = save.discovered < min(21, oldRank + 1) ? save.discovered + 12 : -1;
    for (int j = 0; j < total - 1; j++) {
        int pick = -1, best = -1, ties = 0;
        for (int i = 0; i < num; i++) {
            int id = pool[i], priority = (save.stars[id] < 15);
            if (fresh >= 0 && wants(id, fresh))
                priority += 2;
            if (id == firstGuest)
                priority += 4;
            if (priority > best) {
                best = priority;
                ties = 1;
                pick = i;
            } else if (priority == best && randomIndex(&seed, ++ties) == 0)
                pick = i;
        }
        jobs[j].id = pool[pick];
        if (fresh >= 0 && wants(pool[pick], fresh))
            fresh = -1;
        pool[pick] = pool[--num];
    }
    jobs[total - 1].id = (save.day - 1) % 7;
}
static int orderSpacing(Ticket *t) {
    const int delay[] = {AS_seal0Spacing, AS_seal1Spacing, AS_seal2Spacing, AS_seal3Spacing};
    return delay[save.stars[t->id] / 5];
}
static int speechStep(Ticket *t) {
    return frame < AS_shorterTimingSpacing ? -1 : (frame - AS_shorterTimingSpacing) / orderSpacing(t);
}
static int orderParts(Ticket *t) {
    return 4 + t->order.count + t->order.places / 3;
}
static int talkLength(Ticket *t) {
    return 2 * AS_shorterTimingSpacing + orderParts(t) * orderSpacing(t);
}
static int resultTime(Ticket *t, int base) {
    return base * (5 - t->before / 5) / 5;
}
static int reactionTime(Ticket *t) {
    return resultTime(t, AS_waitLookMax) + resultTime(t, AS_waitBubblesMax);
}
static int tipTime(Ticket *t) {
    return reactionTime(t) + resultTime(t, AS_waitReactMax);
}
static int tipImpact(Ticket *t) {
    return tipTime(t) + resultTime(t, AS_waitTipMax);
}
static int jarLevel(int cents) {
    return cents <= 0 ? 0 : clip((cents + 299) / 300, 2, 10) - 1;
}
static int tipCoins(Ticket *t) {
    return t->tip ? clip(t->avg / 10 - 4, 1, 5) : 0;
}
static int turnTime(Ticket *t) {
    return tipImpact(t) + AS_waitTipTotalMax;
}
static int arrivalGap(void) {
    return min(1500, 9000 / (total - 1));
}
static void moveLine(void) {
    int q = 0;
    for (int i = 0; i < arrived; i++) {
        Ticket *t = jobs + i;
        int destination;
        if (t->phase == DONE)
            destination = AS_offScreenX + 100;
        else if (i < taken)
            destination = AS_waitLineTargetX + q++ * AS_customerSpacing;
        else
            destination = AS_orderLineTargetX + (i - taken) * AS_customerSpacing;
        int delta = destination - t->walkX;
        t->walkX += clip(delta, -AS_walkSpeed, AS_walkSpeed);
        if (delta) {
            t->walkFrame = (t->walkFrame + 1) % 30;
            t->still = 0;
            t->seat = -1;
            t->activityTime = 0;
        } else {
            t->still++;
            if (t->activityTime > 0 && !--t->activityTime)
                t->seat = -1;
            if (t->phase != DONE && t->seat < 0 && (t->still == 6 || t->still % 300 == 0))
                beginActivity(i, i < taken ? q - 1 : i - taken);
        }
    }
}
