/* The four motors retain heat independently of the cups. One unit is
   0.05 on MixScreen's dial, so cooldown has no floating point drift. */
typedef struct {
    int heat, stopped, fx, retract;
} Motor;
static Motor motors[4];
#define HEAT_LIMIT (20 * AS_boostMax)
static int boosting(Ticket *t) {
    return t->phase == MIXING && t == jobs + active && station == 2 && (keys & O) &&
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
        if (index < 0)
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
