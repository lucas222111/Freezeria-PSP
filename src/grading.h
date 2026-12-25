/* BuildScreen moves the needle on a 120 unit track. Accumulate tenths until
   GiveOrderScreen rounds the final grade, including furniture adjustments. */
static int rounded(int n, int d) {
    return (n + d / 2) / d;
}
static void startMeter(Ticket *t) {
    t->pos = t->needle = 0;
    t->direction = 1;
}
static void stepMeter(Ticket *t) {
    int speed = max(AS_meterMinSpeed, AS_meterMaxSpeed - (++t->pos / AS_meterSpeedFrameDecay));
    t->needle += speed * t->direction;
    if (t->needle >= AS_meterRange || t->needle <= 0) {
        t->needle = clip(t->needle, 0, AS_meterRange);
        t->direction = -t->direction;
    }
    if (t->phase == POUR && owns(8))
        t->needle = AS_meterRange / 2;
}
static void gradeMeter(Ticket *t) {
    const int fill[] = {AS_TARGET_FILL_SMALL, AS_TARGET_FILL_MEDIUM, AS_TARGET_FILL_LARGE};
    int off = abs(rounded(t->needle * 100, AS_meterRange) - 50);
    if (t->phase == POUR) {
        int amount =
            fill[t->size] * AS_meterRange + (t->needle - AS_meterRange / 2) * AS_OFFSET_FILL_RANGE;
        off = abs(rounded(amount * 100, fill[t->size] * AS_meterRange) - 100);
        t->fillOffset =
            rounded(t->needle * AS_OFFSET_FILL_RANGE, AS_meterRange) - AS_OFFSET_FILL_RANGE / 2;
    }
    if (t->phase == ADDMIX)
        t->mixOffset = rounded(t->needle * 32, AS_meterRange) - 16;
    t->penalty += max(0, off - 4) * 3;
    if (abs(2 * t->needle - AS_meterRange) <= AS_meterRange / 10) {
        int amount = t->pos < 30 ? 100 : t->pos < 60 ? 50 : 25;
        save.progress[15]++;
        save.progress[19]++;
        if (amount >= 50)
            save.progress[16 + (t->phase - POUR) / 2]++;
        dayTips += amount;
        save.earned += amount;
        save.money += amount;
        rewardTime = 32;
        rewardValue = amount;
    }
}
static int buildGrade(Ticket *t) {
    Recipe *o = &t->order;
    int value = 100 - 34 * (t->size != o->size) - 33 * (t->mix != o->mix) - 33 * (t->syrup != o->syrup);
    value += bonus[sizesAt[t->size]] + bonus[mixesAt[t->mix]] + bonus[syrupsAt[t->syrup]];
    return clip((value * 10 - t->penalty + 5) / 10, 0, 100);
}
static int mixGrade(Ticket *t) {
    int unit = AS_TOTAL_TIME_BLENDING / AS_TIME_DIVISIONS;
    int error = min(unit, abs(t->blend - target[t->order.blend]));
    return min(100, 100 - (max(0, error - 150) * 100 + (unit - 1) / 2) / unit +
                        3 * bonus[33 + t->order.blend]);
}
/* The Flash topper tracks four equal regions and two edge spill bins.
   Each PSP pour sample contributes one node, independently of drawing. */
static int toppingGrade(Ticket *t) {
    Recipe *o = &t->order;
    int requested = 0, actual = 0, matched = 0, wrongSide = 0, used[6] = {0};
    for (int i = 0; i < o->places; i++) {
        requested += o->place[i] >= 0;
        actual += t->choices[i] >= 0;
    }
    for (int i = 0; i < o->places; i++)
        if (o->place[i] >= 0) {
            int best = -1, dist = 3;
            for (int j = 0; j < o->places; j++)
                if (!used[j] && t->choices[j] == o->place[i] && abs(j % 3 - i % 3) < dist) {
                    best = j;
                    dist = abs(j % 3 - i % 3);
                }
            if (best >= 0) {
                used[best] = 1;
                matched++;
                wrongSide += dist;
            }
        }
    int solids = 100 - 10 * abs(requested - actual);
    if (max(requested, actual))
        solids -= 100 - 100 * matched / max(requested, actual);
    solids -= wrongSide * 10;
    int n = max(o->count, t->layer), correct = 0, order = 0, amount = 0, spread = 0, out = 0, cream = 0;
    int counted[4] = {0};
    for (int i = 0; i < t->layer; i++) {
        int v = t->chosen[i];
        for (int j = 0; j < o->count; j++)
            if (!counted[j] && o->top[j] == v) {
                counted[j] = 1;
                correct++;
                order += i == j ? 100 : abs(i - j) == 1 ? 50 : 0;
                break;
            }
        if (v == 0 || v == 1)
            cream += 3 * bonus[topsAt[v]];
        int *bins = t->distribution[i], nodes = 0, distro = 100;
        for (int k = 0; k < 6; k++)
            nodes += bins[k];
        if (!nodes)
            continue;
        out += bins[0] + bins[5];
        amount += max(0, 100 - abs(70 - nodes) / 2);
        for (int k = 1; k <= 4; k++)
            distro -= max(0, abs(25 - rounded(100 * bins[k], nodes)) - 15);
        int balance = 100 - max(0, abs(50 - rounded(100 * (bins[1] + bins[2]), nodes)) - 15);
        spread += max(0, distro + balance);
    }
    int poured = 100;
    if (n) {
        poured = 100 * correct / n - (100 - rounded(order, n)) / 2;
        poured -= 100 - rounded(amount, n);
        poured -= 100 - rounded(spread, n * 2);
    }
    int combined = rounded(max(0, solids) + max(0, poured), 2);
    return max(0, min(100, combined + cream) - min(80, out));
}
static int serviceQuality(void) {
    int sum = 0;
    for (int i = 0; i < 4; i++)
        sum += dayScores[i] / total;
    return (sum + 2) / 4;
}
