/* trainingMC label numbers. Empty frames are the automatic transitions
   between the original input gates, including each machine's pour. */
static Career beforePractice;
static void practiceStart(void) {
    if (!practice)
        beforePractice = save;
    practice = 1;
    memset(&save, 0, sizeof(save));
    save.worker = beforePractice.worker;
    save.day = save.discovered = 1;
    initialRoom(&save);
    startDay();
}
static void practiceEnd(void) {
    save = beforePractice;
    practice = guide = tipLesson = toastTime = 0;
    roomEffects();
    go(HUB);
}
static int lessonId(void) {
    if (tipLesson)
        return tipLesson;
    if (!guide)
        return 0;
    if (state == TALK)
        return 7;
    if (state == RESULT)
        return 31;
    if (state != PLAY)
        return 0;
    if (guide != 11)
        return guide;
    Ticket *t = jobs;
    switch (t->phase) {
    case POUR:
        return 11;
    case PICKMIX:
        return t->flow ? 12 : 13;
    case ADDMIX:
        return 14;
    case PICKSIR:
        return t->flow ? 15 : 16;
    case ADDSIR:
        return 17;
    case READY:
        return t->flow ? 18 : 19;
    case MIXING:
        return t->blend >= target[t->order.blend] ? 21 : 20;
    case TOPPING:
        return 22 + t->layer * 2 + (t->pos > 0);
    case PLACE:
        for (int j = 0; j < 3; j++)
            if (t->choices[j] != t->order.place[j])
                return 28;
        return 29;
    case SERVE:
        return 30;
    default:
        return 0;
    }
}
/* High bits of the legacy medal word are unused by both save versions.
   Keep the current on-disk layout, including the checksummed byte count. */
static int lessonBit(int n) {
    return 1 << (n - 34 + 8);
}
static void offerLesson(int n) {
    if (!(save.medals & lessonBit(n)))
        tipLesson = n;
}
static void contextualLessons(void) {
    if (guide || practice || tipLesson)
        return;
    if (state == EDITOR)
        offerLesson(held < 0 ? 40 : 41 + decor[held].type);
    if (state == HUB && ribbonActive())
        offerLesson(38);
    if (!tipLesson && state == HUB && !(save.medals & lessonBit(39))) {
        for (int i = 0; i < 72; i++)
            if (save.stock[i] > used(i)) {
                offerLesson(39);
                break;
            }
    }
    if (state == RESULT && !jobs[active].id && save.ribbon == save.day &&
        frame >= tipTime(jobs + active))
        offerLesson(38);
    if (state != PLAY)
        return;
    Ticket *t = jobs + active;
    if (!station && taken < arrived && jobs[taken].id < 7)
        offerLesson(jobs[taken].id ? 36 : 37);
    if (station == 1 && taken > served && t->phase == SIZE && available(sizesAt[2]))
        offerLesson(34);
    if (station == 2 && t->phase == MIXING && owns(t->mixer + 1))
        offerLesson(35);
}
static int trainingInput(void) {
    if (tipLesson) {
        if (pressed & (X | O)) {
            save.medals |= lessonBit(tipLesson);
            tipLesson = 0;
            if (state == HUB || state == EDITOR)
                persist();
        }
        return 1;
    }
    if (!guide || (state != PLAY && state != TALK && state != RESULT))
        return 0;
    if (pressed & TRI) {
        if (practice)
            practiceEnd();
        else {
            if (guide <= 4)
                station = 0;
            guide = 0;
        }
        return 1;
    }
    if (state != PLAY || pressed & START)
        return 0;
    pressed &= ~(L | R | SQ | O);
    if (guide <= 4) {
        if (pressed & X) {
            guide = guide == 4 ? 6 : guide + 1;
            station = guide == 6 ? 0 : guide - 1;
        }
        moveLine();
        return 1;
    }
    if (guide == 32) {
        if (pressed & X) {
            if (practice)
                practiceEnd();
            else
                guide = 0;
        }
        return 1;
    }
    if (guide >= 8 && guide <= 10) {
        if (pressed & X)
            guide++;
        return guide <= 10;
    }
    Ticket *t = jobs;
    int n = lessonId();
    if (n == 12 || n == 15 || n == 18 || n == 20 || (n == 13 && t->mix != t->order.mix) ||
        (n == 16 && t->syrup != t->order.syrup) || (n == 28 && t->sel != 11) ||
        (n >= 22 && n <= 27 && t->sel != t->order.top[t->layer]))
        pressed &= ~X;
    if (n == 28)
        pressed &= ~SELECT;
    if (n == 29)
        pressed &= ~X;
    if (pressed & X)
        repeat &= ~(LEFT | RIGHT | UP | DOWN);
    return 0;
}
