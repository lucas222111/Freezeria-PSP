/* The four motors retain heat independently of the cups. One unit is
   0.05 on MixScreen's dial, so cooldown has no floating point drift. */
typedef struct {
    int heat, stopped, fx, retract, whisk;
} Motor;
static Motor motors[4];
#define HEAT_LIMIT (20 * AS_boostMax)
static int boosting(Ticket *t) {
    return !lifting && t->phase == MIXING && t == jobs + active && station == 2 && (keys & O) &&
           owns(t->mixer + 1) && !motors[t->mixer].stopped;
}
static void detachCup(Ticket *t) {
    if (t->mixer < 0)
        return;
    motors[t->mixer].retract = 7;
    t->lastMotor = t->mixer;
    t->mixer = -1;
}
static int inBlendZone(const Ticket *t) {
    return t->phase == MIXING && abs(t->blend - target[t->order.blend]) <= 150;
}
static int transferring(const Ticket *t) {
    return station == 3 && t->phase == TOPPING && t->flow > 5 && !t->pos && !t->layer &&
           t->lastMotor >= 0;
}
static void tickMotors(void) {
    for (int k = 0; k < 4; k++) {
        Motor *m = motors + k;
        int index = mixerUser(k);
        if (m->retract)
            m->retract--;
        int boost = index >= 0 && boosting(jobs + index);
        m->heat = clip(m->heat + (boost ? 20 : -1), 0, HEAT_LIMIT);
        if (m->heat == HEAT_LIMIT && !m->stopped) {
            m->stopped = 1;
            m->fx = 1;
            sound(BURN);
        }
        if (!m->heat)
            m->stopped = 0;
        if (m->fx) {
            m->fx++;
            if (m->fx == AS_checkBurnoutFrame && m->stopped)
                m->fx = 36;
            if (m->fx > 112)
                m->fx = 0;
        }
        if (index < 0 || (lifting && index == active))
            continue;
        Ticket *v = jobs + index;
        v->heat = m->heat;
        v->burned = m->stopped;
        if (m->stopped)
            continue;
        int old = v->blend, goal = target[v->order.blend];
        v->blend = min(AS_TOTAL_TIME_BLENDING, old + (boost ? 2 : save.day == 1 ? 4 : 1));
        v->spin = (v->spin + 1) % 72;
        /* Day one's faster scoring clock does not speed up the holder. */
        v->scroll += boost ? 2 : 1;
        if (v->scroll >= 100)
            v->scroll -= 40;
        if (guide)
            v->blend = min(goal, v->blend);
        if (old < goal && v->blend >= goal && owns(5 + v->order.blend)) {
            sound(ALARM);
            toast(fmt("Ticket %d is ready!", index + 1));
        }
    }
}

// MixScreen positions in stage coordinates, adapted to the two PSP layouts.
static int motorX(int k) {
    return handheld ? 133 + k * 67 : 111 + k * 76;
}
// Footprint center on the recessed ellipse, plus the near lip of the glass.
// Clip 2092 has its socket at row 155/225. BASE omits the first 140 rows.
static int motorY(void) {
    return (handheld ? 163 + 10 : 46 + 112) + 5;
}
static int beltY(void) {
    return handheld ? 195 : 186;
}
static int beltX(Ticket *t) {
    int goal = handheld ? 51 : 39;
    int x = -54;
    for (int i = 0; i < t->beltAge && x < goal; i++)
        x += (goal - x + 3) / 4;
    return x;
}
static int coasterX(void) {
    return handheld ? 291 : 322;
}
static int trashX(void) {
    return handheld ? 168 : 119;
}
static void seatCup(Ticket *t, int k, int x, int y) {
    if (t->mixer >= 0)
        detachCup(t);
    t->mixer = t->sel = k;
    motors[k].retract = 0;
    t->heat = motors[k].heat;
    t->burned = 0;
    t->returningCup = 0;
    t->originX = x;
    t->originY = y;
    t->flow = 12;
    t->phase = MIXING;
    sound(STARTMIX);
}
static void sendCup(Ticket *t, int x, int y) {
    detachCup(t);
    t->returningCup = 0;
    t->originX = x;
    t->originY = y;
    t->phase = TOPPING;
    t->selectionAge = 0;
    t->flow = 12;
    station = 3;
    t->sel = t->pos = 0;
    sound(STOP);
}
enum { DROP_NONE = -1, DROP_NEXT = 4, DROP_TRASH = 5 };
static int mixerDrop(void) {
    if (liftY >= 202) {
        if (abs(liftX - coasterX()) < 47)
            return DROP_NEXT;
        if (abs(liftX - trashX()) < 44)
            return DROP_TRASH;
    }
    if (abs(liftY - motorY()) <= 32)
        for (int k = 0; k < 4; k++)
            if (abs(liftX - motorX(k)) <= 33)
                return k;
    return DROP_NONE;
}
static int freeHolder(int k) {
    if (k < 0 || k >= 4 || motors[k].stopped)
        return 0;
    int owner = mixerUser(k);
    return owner < 0 || (lifting && owner == active);
}
// Keep the stick coordinates continuous while guiding the glass onto a free
// holder. Horizontal drags straight off the waiting tray must also line up.
static void liftedPosition(int k, int *x, int *y) {
    *x = liftX;
    *y = liftY;
    if (freeHolder(k)) {
        int dx = liftX - motorX(k), dy = liftY - motorY();
        int side = clip(abs(dx) - 9, 0, 23);
        int vertical = dy >= 0 ? clip(dy - 23, 0, 9) * 23 / 9 : clip(-dy - 9, 0, 23);
        int d = max(side, vertical);
        *x = motorX(k) + dx * d / 23;
        *y = motorY() + dy * d / 23;
    }
}
// MixScreen.rolloverBlender / rolloutBlender play opposite halves of
// whisk_491. An occupied holder never responds to a second cup.
static void tickWhisks(void) {
    int over = lifting ? mixerDrop() : -1;
    for (int k = 0; k < 4; k++) {
        Motor *m = motors + k;
        int j = mixerUser(k);
        int arriving = j >= 0 && (jobs[j].flow > 6 || jobs[j].returningCup);
        int raise = arriving || m->retract || (k == over && freeHolder(k));
        int pose = m->whisk;
        if (raise) {
            if (pose > 6)
                pose = 13 - pose;
            m->whisk = min(6, pose + 1);
        } else if (pose) {
            if (pose < 6)
                pose = 13 - pose;
            m->whisk = pose >= 12 ? 0 : pose + 1;
        }
    }
}
// X remains a shortcut. The stick replaces press, drag and mouse-up.
// Keep the previous mixer reserved while a cup is off its spindle.
static int dragMixerCup(Ticket *t) {
    int dx = abs(analog) > 36 ? analog / 10 : 0, dy = abs(stickY) > 36 ? stickY / 10 : 0;
    if (!dx && !dy)
        liftArmed = 1;
    if (!lifting) {
        if (!liftArmed || max(abs(analog), abs(stickY)) < 62 || t->flow || (keys & (X | O)))
            return 0;
        if (guide && t->phase == MIXING && !inBlendZone(t))
            return 0;
        toastTime = 0;
        lifting = 1;
        t->returningCup = 0;
        liftX = t->phase == READY ? max(39, beltX(t)) : motorX(t->mixer);
        liftY = t->phase == READY ? beltY() : motorY();
        if (t->mixer >= 0)
            motors[t->mixer].retract = 7;
        sound(CLICK);
    }
    if ((dx || dy) && !(pressed & (X | O))) {
        liftX = clip(liftX + dx, 32, handheld ? 366 : 349);
        liftY = clip(liftY + dy, 116, 226);
        return 1;
    }
    int targetSlot = mixerDrop();
    int available = freeHolder(targetSlot), x, y;
    liftedPosition(targetSlot, &x, &y);
    lifting = 0;
    if (t->mixer >= 0)
        motors[t->mixer].retract = 0;
    liftArmed = !dx && !dy;
    if (pressed & O) {
        targetSlot = DROP_NONE;
        available = 0;
    }
    if (targetSlot == DROP_TRASH && !guide)
        go(TRASH);
    else if (targetSlot == DROP_NEXT && t->phase == MIXING &&
             (!guide || t->blend >= target[t->order.blend]))
        sendCup(t, liftX, liftY);
    else if (available)
        seatCup(t, targetSlot, x, y);
    else {
        // Cup.returnToBlender also runs for an occupied drop. Keep the original
        // assignment and allow a new drag immediately during the return.
        t->originX = x;
        t->originY = y;
        t->returningCup = 6;
    }
    return 1;
}
