/* Simulation ticks at 30 Hz. Each ticket owns its cup and blender state. */
enum {
    TITLE,
    FILES,
    CHOOSE,
    STORY,
    HUB,
    SHOP,
    BOOK,
    PLAY,
    DELIVERY,
    RESULT,
    SUMMARY,
    PAUSE,
    CONFIRM_DAY,
    TRASH,
    ERASE,
    HELP,
    RECORDS,
    CREDITS,
    REPORT,
    EDITOR,
    INVENTORY,
    BADGES,
    TALK,
    REVEAL,
    AWARDS,
    PAYCHECK,
    OPENING
};
enum { SIZE, POUR, PICKMIX, ADDMIX, PICKSIR, ADDSIR, READY, MIXING, TOPPING, PLACE, SERVE, DONE };
typedef struct {
    int magic, worker, day, points, money, earned, served, perfect, items, poster;
    int stars[55], visits[55], best, medals;
    int hat, wall, floor, ribbon, progress[80], first[55], discovered;
    uint8_t earnedBadge[80], stock[102], layout[160], padding[2];
    uint32_t check;
} Career;
typedef struct {
    int16_t y;
    int8_t x, land;
    uint8_t speed, rest, variant, link, miss;
} PourDrop;
typedef struct {
    PourDrop pieces[100];
    uint16_t height[17];
    int count, settled, continuous;
} PourLayer;
typedef struct {
    PourLayer toppings[4];
    uint8_t garnishAge[6], squeeze, spoonAge, returnTicks, returnTool;
    int8_t returnX, returnY;
    int id, phase, size, mix, syrup, aim, penalty, wait, blend, mixer, heat, burned;
    int binAge, beltAge, originX, originY;
    int lastMotor, flow, layer, pour[4][7], chosen[4], pos, choices[6], cursor, sel, score[4], avg, tip;
    int points, before, drop, dropSlot, seat, lineWait;
    int selectionAge, spin, scroll, needle, direction, fillOffset, mixOffset, distribution[4][6];
    int walkX, walkFrame, still, activityTime, activityLength, activityStart;
    Recipe order;
} Ticket;
static int guide, tipLesson, practice;
static int rewardTime, rewardValue;
static int handheld, stationWait, forceClicks;
static int category, gridX, gridY, held = -1, origin = -1, inv[102], invCount, newBadges[80], newCount,
                                   newIndex;
static int closing, dayPoints, firstGuest, revealIndex, activeMusic;
static Career saves[3], save;
static Ticket jobs[8];
static int state = TITLE, slot, menu, station, active, arrived, taken, served, total, timeLeft;
static int frame, dayTips, dayScores[4], payday, oldRank, saveError, helpReturn, prevMenu;
static int focus, bookIndex, story, toastTime;
static char message[80];
static const char *const sizes[] = {"Small", "Medium", "Large"};
static const char *const mixNames[] = {"NB Cups",      "Strawberries", "Marshmallows", "Creameo Bits",
                                       "Cookie Dough", "Blueberries",  "Yum n' Ms",    "Pineapple"};
static const char *const syrups[] = {"Chocolate", "Strawberry", "Mint", "Banana", "Vanilla", "Rainbow"};
static const char *const blends[] = {"Chunky", "Regular", "Smooth"};
static const char *const tops[] = {"Whipped Cream", "Choco Cream",  "Choc Sauce",   "Berry Sauce",
                                   "Butterscotch",  "Blueb. Sauce", "Choc Chips",   "Sprinkles",
                                   "Shaved Mints",  "Peanuts",      "Trop. Charms", "Cherry",
                                   "Creameo",       "Cookie",       "Banana",       "Gummy Onion"};
static const int target[] = {900, 1800, 2700};
static int rankOf(int p) {
    int r = 1;
    while (r < 47 && p >= (r + 1) * 150) {
        p -= (r + 1) * 150;
        r++;
    }
    return r;
}
static int rank(void) {
    return rankOf(save.points);
}
static int owns(int i) {
    return (save.items >> i) & 1;
}
static int medal(int i) {
    return save.earnedBadge[i];
}
static int countMedals(void) {
    int n = 0;
    for (int i = 0; i < 80; i++)
        n += medal(i);
    return n;
}
static uint32_t digest(Career *s, unsigned length) {
    uint32_t v = 91351;
    const uint8_t *p = (const uint8_t *)s;
    for (unsigned i = 0; i < length; i++)
        v = v * 31 + p[i];
    return v;
}
static uint32_t checksum(Career *s) {
    return digest(s, sizeof(*s) - 4);
}
static void initialRoom(Career *s) {
    s->wall = 72;
    s->floor = 91;
    s->stock[72] = s->stock[91] = 1;
}
static int readSave(int i, Career *s, const char *ext) {
    FILE *f = fopen(fmt("slot%d.%s", i + 1, ext), "rb");
    if (!f)
        return 0;
    memset(s, 0, sizeof(*s));
    size_t size = fread(s, 1, sizeof(*s), f);
    fclose(f);
    if (s->magic != 0x46525a31 || s->day < 1 || (unsigned)s->worker >= 2)
        return 0;
    if (size == 492 && (unsigned)s->poster <= 6 && (uint32_t)s->hat == digest(s, 488)) {
        /* Legacy poster bits overlap the new hat purchases. */
        int map[] = {11, 2, 10, 16, 14, 17};
        s->hat = 0;
        initialRoom(s);
        for (int j = 0; j < 6; j++)
            if ((s->items >> (9 + j)) & 1)
                s->stock[map[j]] = 1;
        if (s->poster)
            s->layout[17] = map[s->poster - 1] + 1;
        s->items &= 511;
        s->discovered = min(21, rankOf(s->points));
        s->progress[33] = s->progress[34] = (s->day - 1) / 7;
        s->progress[24] = s->perfect;
        s->check = checksum(s);
        return 1;
    }
    if (size != sizeof(*s) || s->check != checksum(s) || s->discovered < 1 || s->discovered > 21 ||
        (unsigned)s->hat > 7 || s->wall < 72 || s->wall >= 91 || s->floor < 91 || s->floor >= 102)
        return 0;
    for (int j = 0; j < 160; j++)
        if (s->layout[j] > 72)
            return 0;
    for (int j = 0; j < 55; j++)
        if ((unsigned)s->stars[j] > 15)
            return 0;
    return 1;
}
static void loadSaves(void) {
    // An interrupted rotation can leave the new, fully written file in .tmp.
    for (int i = 0; i < 3; i++)
        if (!readSave(i, &saves[i], "sav") && !readSave(i, &saves[i], "tmp") &&
            !readSave(i, &saves[i], "bak"))
            memset(saves + i, 0, sizeof(Career));
}
static void persist(void) {
    save.check = checksum(&save);
    saveError = 1;
    const char *temp = fmt("slot%d.tmp", slot + 1), *dest = fmt("slot%d.sav", slot + 1),
               *bak = fmt("slot%d.bak", slot + 1);
    FILE *f = fopen(temp, "wb");
    if (!f)
        return;
    int ok = fwrite(&save, sizeof(save), 1, f) == 1;
    if (fclose(f) || !ok)
        return;
    Career verify;
    if (!readSave(slot, &verify, "tmp"))
        return;
    if (readSave(slot, &verify, "sav")) {
        remove(bak);
        if (rename(dest, bak))
            return;
    } else
        remove(dest);
    if (rename(temp, dest))
        return;
    saves[slot] = save;
    saveError = 0;
}
static int cupCached;
enum { GRAB_DELAY = 7 };
static int grabAge, grabIndex, stickY, stickRepeat, pull;
static int draggingSlip, stickArmed;
static int lifting, liftX, liftY, liftArmed;
typedef struct {
    int x, y, scale;
} TicketPose;
static TicketPose slip[8];
static int holdingTicket(void) {
    return state == PLAY && grabAge >= GRAB_DELAY;
}
static void go(int s) {
    grabAge = 0;
    lifting = liftArmed = 0;
    draggingSlip = stickArmed = 0;
    if (s == RESULT)
        cupCached = 0;
    if (s != PAUSE && s != CONFIRM_DAY && !(s == PLAY && state == PAUSE))
        rewardTime = 0;
    state = s;
    frame = menu = toastTime = 0;
}
static void toast(const char *s) {
    snprintf(message, sizeof(message), "%s", s);
    toastTime = 32;
}
static int move(int n, int horizontal) {
    int d = !!(repeat & (horizontal ? RIGHT : DOWN)) - !!(repeat & (horizontal ? LEFT : UP));
    if (d)
        sound(CLICK);
    return (n + d);
}
static int cycle(int n, int count, int horizontal) {
    return (move(n, horizontal) + count) % count;
}
static void resetCup(Ticket *t) {
    int id = t->id, wait = t->wait;
    Recipe o = t->order;
    int seat = t->seat, lineWait = t->lineWait;
    int x = t->walkX, age = t->still, anim = t->activityTime, span = t->activityLength,
        pose = t->activityStart;
    memset(t, 0, sizeof(*t));
    t->id = id;
    t->wait = wait;
    t->order = o;
    t->seat = seat;
    t->lineWait = lineWait;
    t->walkX = x;
    t->still = age;
    t->activityTime = anim;
    t->activityLength = span;
    t->activityStart = pose;
    t->size = 1;
    t->lastMotor = t->mixer = -1;
    t->aim = -45;
    t->cursor = 1;
    for (int i = 0; i < 6; i++)
        t->choices[i] = -1;
}
static int workerCustomer(int i) {
    return (i == 7 && save.worker) ? 54 : i;
}
/* Indices correspond to UserData.toppingIndexes. The first 13 are unlocked. */
static const int sizesAt[] = {22, 0, 16};
static const int mixesAt[] = {3, 4, 19, 17, 13, 5, 27, 24};
static const int syrupsAt[] = {1, 14, 18, 25, 2, 32};
static const int topsAt[] = {10, 26, 11, 12, 21, 29, 15, 9, 23, 8, 31, 6, 7, 28, 20, 30};
static const char *const additions[] = {
    "Cookie Dough", "Strawberry Syrup", "Chocolate Chips", "Large Cup",       "Creameo Bits",
    "Mint Syrup",   "Marshmallows",     "Banana",          "Butterscotch",    "Small Cup",
    "Shaved Mints", "Pineapple",        "Banana Syrup",    "Choco Cream",     "Yum n' Ms",
    "Cookies",      "Blueberry Sauce",  "Gummy Onions",    "Tropical Charms", "Rainbow Syrup"};
static int available(int index) {
    return index < 13 + min(20, oldRank) - (save.day == 1);
}
static int unlockedChoice(int v, int count, int horizontal, const int *at) {
    int newChoice = cycle(v, count, horizontal);
    if (newChoice == v)
        return v;
    int d = (newChoice == ((v + 1) % count)) ? 1 : count - 1;
    while (!available(at[newChoice]))
        newChoice = (newChoice + d) % count;
    return newChoice;
}
static void adaptOrder(Recipe *o, int id) {
    int number = (id == 54 ? 7 : id) + 1;
    if (!available(sizesAt[o->size]))
        o->size = 1;
    if (!available(mixesAt[o->mix]))
        o->mix = number % 2;
    if (!available(syrupsAt[o->syrup]))
        o->syrup = number % 3 == 0 ? 4 : number % 3 == 1 && available(syrupsAt[1]) ? 1 : 0;
    int n = 0;
    for (int i = 0; i < o->count; i++) {
        int v = o->top[i];
        if (available(topsAt[v]))
            o->top[n++] = v;
        else if (v == 1)
            o->top[n++] = 0;
    }
    o->count = n;
    n = 0;
    for (int i = 0; i < o->places; i += 3) {
        int any = 0;
        for (int j = 0; j < 3; j++) {
            int v = o->place[i + j];
            if (v >= 0 && !available(topsAt[v]))
                v = -1;
            o->place[n + j] = v;
            any |= v >= 0;
        }
        if (any)
            n += 3;
    }
    o->places = n;
}
#include "career.h"
#include "customers.h"
#include "grading.h"
static int mixerUser(int k) {
    for (int i = 0; i < taken; i++)
        if (jobs[i].mixer == k)
            return i;
    return -1;
}
#include "blenders.h"
#include "topping_physics.h"
static void startDay(void) {
    memset(slip, 0, sizeof(slip));
    memset(motors, 0, sizeof(motors));
    guide = save.day == 1 ? 1 : 0;
    tipLesson = 0;
    int counts[] = {4, 4, 4, 5, 5, 5, 6, 6, 7, 7, 8};
    total = save.day == 1 ? 2 : counts[min(10, rank())];
    station = active = taken = served = dayTips = payday = 0;
    arrived = 1;
    oldRank = rank();
    timeLeft = arrivalGap();
    stationWait = forceClicks = 0;
    memset(dayScores, 0, sizeof(dayScores));
    memset(jobs, 0, sizeof(jobs));
    closing = dayPoints = newCount = newIndex = 0;
    held = origin = -1;
    roomEffects();
    decideLineup();
    for (int i = 0; i < total; i++) {
        Ticket *t = jobs + i;
        t->walkX = AS_offScreenX;
        t->order = t->id ? recipes[t->id] : criticOrder(save.day);
        adaptOrder(&t->order, t->id);
        resetCup(t);
        t->seat = -1;
    }
    go(PLAY);
    sound(OPEN);
}
static int destStation(Ticket *t) {
    return t->phase < READY ? 1 : t->phase < TOPPING ? 2 : 3;
}
static int aimZone(int x) {
    return clip((x + 49) / 14, 0, 6);
}
static void finishDay(void) {
    int avg = serviceQuality();
    save.best = max(save.best, avg);
    save.progress[27] += avg >= 90;
    save.progress[28] += avg >= 95;
    if (save.day % 7 == 0) {
        payday = 10000 + (rank() - 1) * 500;
        save.money += payday;
        save.progress[33]++;
        save.progress[34]++;
    }
    save.day++;
    evaluateBadges();
    persist();
    go(REPORT);
    sound(END);
}
static void serve(Ticket *t) {
    Recipe *o = &t->order;
    int lineDelay = max(0, t->lineWait - AS_idealWaitBeforeOrder - 30 * waitBonus);
    int prepDelay = max(0, t->wait - t->lineWait - target[o->blend] - 1050 - AS_idealWaitForOrderBuffer -
                               30 * waitBonus);
    t->score[0] = max(0, 100 - (lineDelay + prepDelay + 99) / 100);
    t->score[1] = buildGrade(t);
    t->score[2] = mixGrade(t);
    t->score[3] = toppingGrade(t);
    for (int i = 0; i < 4; i++) {
        dayScores[i] += t->score[i];
        t->avg += t->score[i];
    }
    t->avg /= 4;
    if (t->id < 7)
        t->avg = max(0, (t->avg - AS_closerCutoff) * 100 / (100 - AS_closerCutoff));
    int *stars = &save.stars[t->id];
    t->before = *stars;
    int seal = *stars / 5;
    if (t->avg >= 80)
        *stars = min(*stars + 1, 15);
    else if (t->avg < 60)
        *stars = seal * 5;
    t->points = *stars / 5 > seal ? 3 * t->avg : (t->avg * (1000 + 333 * seal) + 500) / 1000;
    save.points += t->points;
    dayPoints += t->points;
    int base = AS_maxTip + seal * AS_extraTipPerBadge + AS_extraTipForRibbon * ribbonActive() +
               300 * (bonus[36] && inFamily(t->id));
    t->tip = max(0, ((2 * t->avg - 100) * base + 50) / 100);
    if (*stars / 5 > seal)
        t->tip = 900;
    if (t->avg == 100)
        save.perfect++;
    if (!t->id && t->avg >= 80) {
        save.ribbon = save.day;
        save.progress[25]++;
        save.progress[26]++;
    }
    if (!save.visits[t->id])
        save.first[t->id] = save.day;
    save.visits[t->id]++;
    save.served++;
    save.money += t->tip;
    save.earned += t->tip;
    recordOrder(t);
    evaluateBadges();
    dayTips += t->tip;
    served++;
    t->phase = DONE;
    t->walkX = AS_leaveLineTargetX;
    t->walkFrame = t->still = 0;
    t->seat = -1;
    go(RESULT);
    sound(33);
}
static void nextTicket(void) {
    for (int i = 1; i <= taken; i++) {
        int j = (active + i) % taken;
        if (jobs[j].phase != DONE) {
            active = j;
            station = destStation(jobs + j);
            return;
        }
    }
    station = 0;
}
static void arrive(void) {
    arrived++;
    timeLeft = arrivalGap();
    stationWait = forceClicks = 0;
    if (station == 0 || owns(0))
        sound(CHIME);
    if (station != 0)
        toast("New customer at Order!");
}
static int buildDuration(int phase) {
    return phase == PICKMIX ? 36 : phase == PICKSIR ? 24 : 29;
}
static int freeMixer(int first) {
    for (int n = 0; n < 4; n++) {
        int k = (first + n) % 4;
        if (!motors[k].stopped && mixerUser(k) < 0)
            return k;
    }
    return first;
}
static void visitStation(int dest) {
    station = dest;
    if (!dest || taken == served || destStation(jobs + active) == dest)
        return;
    // Keep the selected order if possible. Otherwise jump to work at this
    // station, taking a blender in its scoring window before an idle cup.
    int choice = -1, priority = -1;
    for (int i = 0; i < taken; i++) {
        Ticket *v = jobs + i;
        if (v->phase == DONE || destStation(v) != dest)
            continue;
        int score = 0;
        if (v->phase == MIXING)
            score = inBlendZone(v) ? 5000 + v->blend - target[v->order.blend] : v->burned ? 4500 : 1;
        if (score > priority) {
            choice = i;
            priority = score;
        }
    }
    if (choice >= 0)
        active = choice;
}
// Hanger selection skips served guests and retains each original ticket number.
static int openTicket(int index) {
    for (int j = 0; j < taken; j++)
        if (jobs[j].phase != DONE && index-- == 0)
            return j;
    return active;
}
static int handleTickets(void) {
    int count = taken - served;
    if (!grabAge) {
        if (!(pressed & SQ))
            return 0;
        if (!count) {
            nextTicket();
            return 1;
        }
        stickRepeat = 0;
        pull = 0;
        grabIndex = 0;
        while (grabIndex < count - 1 && openTicket(grabIndex) != active)
            grabIndex++;
    }
    toastTime = 0;
    if (pressed & O) {
        grabAge = 0;
        return 1;
    }
    if (!(keys & SQ)) {
        if (holdingTicket()) {
            active = openTicket(grabIndex);
            station = destStation(jobs + active);
        } else
            nextTicket();
        grabAge = 0;
        sound(CLICK);
        return 1;
    }
    if (grabAge < 30)
        grabAge++;
    if (holdingTicket()) {
        int previous = grabIndex;
        if (repeat & (LEFT | RIGHT))
            grabIndex = cycle(grabIndex, count, 1);
        else if (abs(analog) < 42)
            stickRepeat = 0;
        else if (abs(analog) > 65) {
            int direction = analog > 0 ? 1 : -1;
            if (direction * stickRepeat <= 0) {
                grabIndex = (grabIndex + count + direction) % count;
                stickRepeat = direction * 10;
            } else
                stickRepeat -= direction;
        }
        if (grabAge == GRAB_DELAY || grabIndex != previous)
            sound(CLICK);
        if (abs(stickY) > 35)
            pull = clip(pull + stickY / 8, 0, 94);
        else if (keys & (UP | DOWN))
            pull = clip(pull + (keys & DOWN ? 12 : -12), 0, 94);
    }
    return 1;
}
static int ticketFocus(void) {
    return holdingTicket() ? openTicket(grabIndex) : active;
}
static int easeTicket(int x, int targetValue) {
    // Ticket.updateTicketPosition uses tweenSpeed = 2, then snaps near the target.
    return targetValue + (x - targetValue) / 2;
}
// Cup.addTicketHolder: local x 450 to 68, easing halfway each tick.
// Ticket.moveToTray scales the attached ticket to 45 percent.
static int holderX(void) {
    return (handheld ? 200 : 182) + 81;
}
static int holderY(void) {
    return handheld ? 153 : 142;
}
static int deliveryOffset(void) {
    return state == DELIVERY ? max(0, frame - 9) * 75 * 480 / 640 : 0;
}
static int overHolder(void) {
    TicketPose a = slip[active];
    return abs(a.x - holderX()) <= 26 && a.y >= 113;
}
static void moveTickets(void) {
    int focusTicket = ticketFocus(), count = taken - served;
    for (int i = 0, k = 0; i < taken; i++) {
        if (jobs[i].phase == DONE)
            continue;
        int x = 184 + (2 * k - count + 1) * 18;
        k++;
        int y = 5, scale = 25;
        if (i == focusTicket) {
            if (holdingTicket()) {
                scale = 62 + pull * 38 / 94;
                y = 21 + pull / 4;
            } else {
                x = 430;
                y = 7;
                scale = 100;
            }
        }
        TicketPose *a = slip + i;
        if (i == active && state == DELIVERY) {
            if (frame >= 9) {
                *a = (TicketPose){holderX() + deliveryOffset(), holderY(), 45};
                continue;
            }
            x = holderX();
            y = holderY();
            scale = 45;
        } else if (i == active && draggingSlip)
            continue;
        if (!a->scale)
            *a = (TicketPose){x, y, scale};
        a->x = easeTicket(a->x, x);
        a->y = easeTicket(a->y, y);
        a->scale = easeTicket(a->scale, scale);
    }
}
static void kitchen(void) {
    Ticket *t = &jobs[active];
    if (pressed & START) {
        go(PAUSE);
        return;
    }
    if (station == 0 && arrived == taken)
        stationWait++;
    else
        stationWait = forceClicks = 0;
    if (arrived < total && save.day > 1) {
        timeLeft--;
        if (timeLeft <= 0 || stationWait >= AS_forceCustomerDelay ||
            (stationWait >= AS_clickForceCustomerDelay && forceClicks >= AS_clicksToForce) ||
            (arrived == taken && timeLeft <= arrivalGap() - min(AS_firstSpawnTiming, arrivalGap())))
            arrive();
    }
    moveLine();
    for (int i = 0; i < arrived; i++) {
        Ticket *v = jobs + i;
        if (v->phase == DONE)
            continue;
        if (v->flow > 0) {
            v->flow--;
            if (!v->flow && t == v && station == 1 && t->phase == READY)
                station = 2;
        }
        if (v->phase == READY && !v->flow && v->beltAge < 24)
            v->beltAge++;
        if (!guide)
            v->wait++;
        moveToppings(v);
        if (v->drop)
            v->drop--;
        if (v->selectionAge < 20)
            v->selectionAge++;
    }
    if (rewardTime)
        rewardTime--;
    tickMotors();
    if (pressed & (L | R | SQ))
        lifting = liftArmed = 0;
    if (pressed & (L | R | SQ))
        draggingSlip = stickArmed = 0;
    if (handleTickets())
        return;
    if (pressed & (L | R)) {
        toastTime = 0;
        visitStation((station + (pressed & R ? 1 : 3)) % 4);
        sound(CLICK);
        return;
    }
    if (station == 0) {
        if (arrived == total && closing < 19)
            closing++;
        if (pressed & X) {
            toastTime = 0;
            if (taken < arrived) {
                active = taken++;
                t = jobs + active;
                t->lineWait = t->wait;
                t->seat = -1;
                t->activityTime = t->still = t->walkFrame = 0;
                t->walkX = AS_offScreenX;
                go(TALK);
                sound(WRITE);
            } else {
                forceClicks++;
                if (taken > served)
                    nextTicket();
            }
        }
        return;
    }
    if (served == taken) {
        if (pressed & X)
            station = 0;
        return;
    }
    if (t->phase == READY && t->flow > 0 && station == 1)
        return;
    if (destStation(t) != station) {
        if (pressed & X)
            station = destStation(t);
        return;
    }
    if (pressed & TRI) {
        go(TRASH);
        return;
    }
    Recipe *o = &t->order;
    int oldSelection = t->sel;
    switch (t->phase) {
    case SIZE:
        t->size = unlockedChoice(t->size, 3, 1, sizesAt);
        if (pressed & X) {
            t->phase = POUR;
            startMeter(t);
            sound(CUP);
        }
        break;
    case POUR:
    case ADDMIX:
    case ADDSIR:
        stepMeter(t);
        if ((pressed & X) || (t->phase == POUR && owns(8))) {
            gradeMeter(t);
            sound(t->phase == POUR ? ICE : t->phase == ADDMIX ? DROP : PUMP);
            t->phase++;
            t->pos = 0;
            t->flow = buildDuration(t->phase);
            if (t->phase == READY)
                t->sel = freeMixer(0);
        } else if (pressed & O) {
            t->phase--;
            t->pos = 0;
        }
        break;
    case PICKMIX:
    case PICKSIR: {
        int n = t->phase == PICKMIX ? 8 : 6;
        int *pick = n == 8 ? &t->mix : &t->syrup;
        const int *at = n == 8 ? mixesAt : syrupsAt;
        *pick = unlockedChoice(*pick, n, 1, at);
        if ((pressed & (UP | DOWN)) && available(at[(*pick + n / 2) % n]))
            *pick = (*pick + n / 2) % n;
        if (pressed & X) {
            t->phase++;
            t->flow = 0;
            startMeter(t);
            sound(CLICK);
        }
        break;
    }
    case READY:
        if (dragMixerCup(t))
            break;
        t->sel = cycle(t->sel, 4, 1);
        if (pressed & X) {
            if (motors[t->sel].stopped)
                toast("Overheated! Choose another blender.");
            else if (mixerUser(t->sel) >= 0)
                toast("Blender busy. Pick a free one.");
            else {
                seatCup(t, t->sel, max(39, beltX(t)), beltY());
            }
        }
        break;
    case MIXING:
        if (dragMixerCup(t))
            break;
        if (t->burned && (pressed & O)) {
            detachCup(t);
            t->phase = READY;
            t->sel = freeMixer((t->lastMotor + 1) % 4);
            t->flow = t->heat = t->burned = 0;
        } else if (pressed & X)
            sendCup(t, motorX(t->mixer), motorY());
        break;
    case TOPPING:
        // ToppingScreen.clickFinish accepts the amounts actually dispensed.
        // Training still requires its original layer and garnish sequence.
        if (!guide && (pressed & SELECT) && !transferring(t)) {
            if (t->pos) {
                t->returnTicks = 8;
                t->returnTool = t->sel;
                t->returnX = nozzleX(t->aim);
                t->returnY = nozzleY(t);
                t->layer++;
            }
            t->phase = SERVE;
            t->flow = 12;
            t->squeeze = t->pos = t->spoonAge = 0;
            toastTime = 0;
            sound(37);
            break;
        }
        if (transferring(t) && ((pressed & (X | LEFT | RIGHT | UP | DOWN)) || abs(analog) > 35))
            t->flow = 0;
        if (!t->pos)
            t->sel = unlockedChoice(t->sel, 11, 0, topsAt);
        if ((keys & (LEFT | RIGHT)) || abs(analog) > 35)
            t->aim = clip(t->aim + ((keys & LEFT) ? -3 : (keys & RIGHT) ? 3 : analog / 32), -59, 59);
        if ((keys & X) && (t->pos || (pressed & X))) {
            if (!t->pos) {
                toastTime = 0;
                if (t->sel == t->returnTool)
                    t->returnTicks = 0;
                t->chosen[t->layer] = t->sel;
                sound(t->sel < 2 ? WHIP : t->sel < 6 ? SAUCE : SHAKE);
            }
            dispense(t);
            t->squeeze = 3;
            int bin = clip((t->aim + 72) / 24, 0, 5);
            t->distribution[t->layer][bin]++;
            if (bin != 0 && bin != 5)
                t->pour[t->layer][aimZone(t->aim)]++;
            if (++t->pos == 70) {
                t->returnTicks = 8;
                t->returnTool = t->sel;
                t->returnX = nozzleX(t->aim);
                t->returnY = nozzleY(t);
                t->pos = 0;
                t->layer++;
                t->squeeze = 0;
                t->sel = 0;
                sound(BOING);
                toast("Layer done!");
                if (t->layer == o->count) {
                    toastTime = 0;
                    t->phase = o->places ? PLACE : SERVE;
                    if (!o->places) {
                        t->flow = 12;
                        sound(37);
                    }
                    t->sel = 11;
                }
            }
        } else if ((pressed & O) && t->pos) {
            memset(&t->toppings[t->layer], 0, sizeof(PourLayer));
            t->squeeze = 0;
            memset(t->distribution[t->layer], 0, sizeof(t->distribution[0]));
            memset(t->pour[t->layer], 0, sizeof(t->pour[0]));
            t->pos = 0;
        }
        break;
    case PLACE:
        t->sel = 11 + unlockedChoice(t->sel - 11, 5, 0, topsAt + 11);
        t->cursor = cycle(t->cursor, 3, 1);
        if (pressed & O)
            t->choices[t->pos + t->cursor] = -1;
        if (pressed & X) {
            t->dropSlot = t->pos + t->cursor;
            t->drop = 9;
            t->garnishAge[t->dropSlot] = 0;
            t->choices[t->dropSlot] = t->sel;
            t->cursor = (t->cursor + 1) % 3;
            sound(GARNISH);
        }
        if (pressed & SELECT) {
            t->pos += 3;
            t->cursor = 1;
            if (t->pos >= o->places) {
                t->spoonAge = 0;
                t->phase = SERVE;
                t->flow = 12;
                sound(37);
            }
        }
        break;
    case SERVE: {
        TicketPose *a = slip + active;
        int dx = abs(analog) > 38 ? analog / 11 : 0, dy = abs(stickY) > 38 ? stickY / 11 : 0;
        if (!dx && !dy)
            stickArmed = 1;
        if (stickArmed && (dx || dy)) {
            if (!draggingSlip)
                sound(CLICK);
            draggingSlip = 1;
            a->x = clip(a->x + dx, 48, 430);
            a->y = clip(a->y + dy, 7, 155);
            a->scale = clip(100 - (a->y - 7) * 55 / 135, 45, 100);
        }
        if (pressed & O) {
            if (draggingSlip)
                draggingSlip = stickArmed = 0;
            else if (o->places) {
                t->phase = PLACE;
                t->binAge = 0;
                t->pos = 0;
                t->sel = 11;
                t->flow = 0;
            }
        } else if ((pressed & X) || (draggingSlip && !dx && !dy && overHolder() && !t->flow)) {
            if (draggingSlip && !overHolder())
                draggingSlip = stickArmed = 0;
            else {
                go(DELIVERY);
                sound(38);
            }
        }
        break;
    }
    }
    if (t->sel != oldSelection)
        t->selectionAge = 0;
}
#include "training.h"
static void update(void) {
    if (trainingInput())
        return;
    frame++;
    if (toastTime)
        toastTime--;
    if (pressed & X)
        sound(CLICK);
    switch (state) {
    case TITLE:
        if (pressed & TRI)
            handheld = !handheld;
        if (pressed & UP)
            menu = 0;
        if ((pressed & DOWN) && !menu)
            menu = 1;
        if (pressed & (LEFT | RIGHT))
            menu = menu ? 1 + cycle(menu - 1, 3, 1) : 1;
        if (pressed & START)
            go(FILES);
        else if (pressed & X) {
            if (!menu)
                go(FILES);
            else if (menu == 1)
                go(RECORDS);
            else if (menu == 2)
                go(CREDITS);
            else
                handheld = !handheld;
        }
        if (pressed & SELECT)
            muted = !muted;
        break;
    case RECORDS:
    case CREDITS:
        if (pressed & (X | O))
            go(TITLE);
        break;
    case FILES:
        slot = cycle(slot, 3, 1);
        if (pressed & O)
            go(TITLE);
        if ((pressed & TRI) && saves[slot].day)
            go(ERASE);
        if (pressed & X) {
            save = saves[slot];
            saveError = 0;
            if (save.day)
                go(HUB);
            else
                go(CHOOSE);
        }
        break;
    case ERASE:
        if (pressed & O)
            go(FILES);
        else if (pressed & SELECT) {
            remove(fmt("slot%d.tmp", slot + 1));
            remove(fmt("slot%d.bak", slot + 1));
            remove(fmt("slot%d.sav", slot + 1));
            loadSaves();
            go(FILES);
        }
        break;
    case CHOOSE:
        menu = cycle(menu, 2, 1);
        if (pressed & O)
            go(FILES);
        else if (pressed & X) {
            memset(&save, 0, sizeof(save));
            save.magic = 0x46525a31;
            save.worker = menu;
            save.day = 1;
            initialRoom(&save);
            save.discovered = 1;
            persist();
            story = 0;
            go(STORY);
        }
        break;
    case STORY:
        if (++story >= (int)(sizeof(camera) / sizeof(camera[0])) || (pressed & (START | O | X)))
            go(HUB);
        break;
    case HUB:
        menu = cycle(menu, 6, 0);
        if (pressed & O)
            go(FILES);
        else if (pressed & X) {
            if (menu == 0) {
                go(OPENING);
                sound(OPEN);
            } else if (menu == 1) {
                category = focus = newCount = 0;
                go(SHOP);
            } else if (menu == 2) {
                bookIndex = 11;
                go(BOOK);
            } else if (menu == 3) {
                openEditor();
            } else if (menu == 4) {
                focus = 0;
                go(BADGES);
            } else {
                prevMenu = 5;
                helpReturn = HUB;
                go(HELP);
            }
        }
        break;
    case SHOP:
    case INVENTORY:
    case EDITOR:
    case BADGES:
        manageShop();
        break;
    case TALK:
        if (frame >= AS_shorterTimingSpacing &&
            (frame - AS_shorterTimingSpacing) % orderSpacing(jobs + active) == 0 &&
            speechStep(jobs + active) < orderParts(jobs + active))
            sound(36);
        if (frame >= talkLength(jobs + active) || (pressed & (X | START))) {
            station = 1;
            if (guide)
                guide = 8;
            go(PLAY);
            sound(38);
        }
        break;
    case REVEAL:
        if (frame >= 85 || (pressed & (X | START)))
            advanceReveal();
        break;
    case PAYCHECK:
    case AWARDS:
        if (pressed & (X | START))
            nextAward();
        break;
    case BOOK:
        bookIndex = cycle(bookIndex, 54, 1);
        if (pressed & (UP | DOWN))
            bookIndex = (bookIndex + (pressed & DOWN ? 9 : 45)) % 54;
        if (pressed & O) {
            go(HUB);
            menu = 2;
        }
        break;
    case HELP:
        if (helpReturn == HUB && (pressed & SQ))
            practiceStart();
        else if (pressed & (O | X | START)) {
            go(helpReturn);
            menu = prevMenu;
        }
        break;
    case OPENING:
        if (frame >= 112 || (pressed & (X | START))) {
            startDay();
            revealIndex = save.discovered;
            advanceReveal();
        }
        break;
    case PLAY:
        kitchen();
        break;
    case PAUSE:
        menu = cycle(menu, 5, 0);
        if (pressed & (START | O))
            go(PLAY);
        else if (pressed & X)
            switch (menu) {
            case 0:
                go(PLAY);
                break;
            case 1:
                prevMenu = menu;
                helpReturn = PAUSE;
                go(HELP);
                break;
            case 2:
                muted = !muted;
                break;
            case 3:
            case 4:
                prevMenu = menu;
                go(CONFIRM_DAY);
                break;
            }
        break;
    case CONFIRM_DAY:
        if (pressed & O) {
            go(PAUSE);
            menu = prevMenu;
        } else if (pressed & START) {
            go(PLAY);
        } else if (pressed & SELECT) {
            if (practice) {
                if (prevMenu == 3)
                    practiceStart();
                else
                    practiceEnd();
            } else {
                save = saves[slot];
                if (prevMenu == 3)
                    startDay();
                else {
                    guide = 0;
                    go(HUB);
                }
            }
        }
        break;
    case TRASH:
        if (pressed & O)
            go(PLAY);
        if (pressed & X) {
            detachCup(jobs + active);
            resetCup(jobs + active);
            station = 1;
            go(PLAY);
        }
        break;
    case DELIVERY: {
        Ticket *t = jobs + active;
        if (t->flow)
            t->flow--;
        moveToppings(t);
        if (frame == 9)
            sound(37);
        if (frame >= 19)
            serve(t);
        break;
    }
    case RESULT:
        if (frame == reactionTime(jobs + active)) {
            int a = jobs[active].avg;
            sound(a == 100  ? PERFECT
                  : a >= 80 ? HAPPY
                  : a >= 70 ? 40
                  : a >= 60 ? 35
                  : a >= 50 ? SAD
                            : 34);
        }
        if (frame == reactionTime(jobs + active) + 9 && jobs[active].avg >= 80)
            sound(GETSTAR);
        if (frame == tipTime(jobs + active) && jobs[active].tip)
            sound(tipCoins(jobs + active) < 3 ? 41 : COINS);
        if (frame == tipImpact(jobs + active) && jobs[active].tip)
            sound(BOING);
        if ((pressed & X) ||
            frame >= turnTime(jobs + active) + (served == total ? AS_waitEndingMax : 0)) {
            if (guide)
                guide = 32;
            if (served == total)
                finishDay();
            else {
                if (served == taken && arrived == taken)
                    arrive();
                go(PLAY);
                nextTicket();
                if (arrived > taken)
                    station = 0;
            }
        }
        break;
    case REPORT:
        if (frame == 24)
            sound(ICE);
        if (frame == 80)
            sound(WHIP);
        if (frame == 119)
            sound(GARNISH);
        if (frame == 145)
            sound(BOING);
        if (frame >= 191 || (pressed & (X | START))) {
            go(SUMMARY);
            sound(COINS);
        }
        break;
    case SUMMARY:
        if (frame == 32 && rank() > oldRank)
            sound(GETSTAR);
        if (pressed & X) {
            if (payday)
                go(PAYCHECK);
            else
                nextAward();
        }
        break;
    }
    if (state == PLAY || state == DELIVERY)
        moveTickets();
    contextualLessons();
    int loop = -1;
    if (state == PLAY && station == 2)
        for (int n = 0; n < taken; n++) {
            Ticket *t = jobs + n;
            if (t->phase == MIXING && !t->burned && !(lifting && n == active)) {
                if (loop < 0)
                    loop = 25;
                if (n == active && (keys & O) && owns(t->mixer + 1) && !t->burned)
                    loop = 39;
            }
        }
    blenderAudio = loop;
    music = ((state == PLAY && !station) || state == TALK || state == RESULT || state == EDITOR) &&
                    activeMusic
                ? activeMusic
            : state == TALK                                                         ? 1
            : state == TITLE || state == FILES || state == CHOOSE || state == STORY ? 0
            : state == PLAY                                                         ? station + 1
                                                                                    : 5;
}
