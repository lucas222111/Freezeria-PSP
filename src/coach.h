/* Keep the stage focus visible at 480x272. The captions and backgrounds
   come from trainingMC. Directional hints describe the PSP controls. */
static void drawLesson(void) {
    int n = lessonId();
    if (!n || !lessons[n][0])
        return;
    int x = 200, y = 167;
    const char *hint = "X  Next      Triangle  Skip training";
    if (tipLesson || n == 32) {
        shade();
        x = 240;
        y = 126;
        hint = "X  Continue";
    } else if (n <= 4) {
        y = n == 1 ? 85 : 128;
        x = 240;
        title(240, n == 1 ? 31 : 49, 1, fmt("%s Station", n == 4 ? "Topping" : stations[n - 1]));
    } else if (n == 6) {
        y = 55;
        x = 315;
        hint = "X  Take order      Triangle  Skip training";
    } else if (n == 7) {
        x = 210;
        y = 205;
        hint = "X  Skip conversation";
    } else if (n <= 10) {
        y = 63;
        if (n == 10) {
            hint = "X  Set cup";
            center(GUIDE_ARROW, 363 + wave(8), 67);
        }
    } else if (n <= 17) {
        if (handheld)
            y = 205;
        hint = n == 13 || n == 16 ? "Left / Right  Choose      X  Select" : "X  Pour in the center";
        if (n == 13)
            center(GUIDE_RING, handheld ? 112 : 80, handheld ? 55 : 65);
        if (n == 16)
            center(GUIDE_RING, handheld ? 275 : 265, handheld ? 75 : 86);
    } else if (n <= 21) {
        y = n == 19 ? 139 : 157;
        hint = n == 19   ? "Left / Right  Choose blender      X  Start"
               : n == 20 ? "Wait for the blend meter"
                         : "X  Stop mixing";
    } else {
        y = 35;
        hint = n < 28    ? "Up / Down  Choose      Hold X + sweep left / right"
               : n == 28 ? "Left / Right  Aim      X  Place cherry"
               : n == 29 ? "Select  Finish row"
                         : "X  Serve";
    }
    char buf[192];
    snprintf(buf, sizeof(buf), "%s", lessons[n]);
    char *line[8] = {buf}, *last = NULL;
    int count = 1;
    for (char *p = buf; *p; p++) {
        if (*p == ' ')
            last = p;
        char keep = p[1];
        p[1] = 0;
        int wide = width(0, line[count - 1]) > 274;
        p[1] = keep;
        if (wide && last && count < 8) {
            *last = 0;
            line[count++] = last + 1;
            last = NULL;
        }
    }
    int h = max(48, 18 + count * 15);
    y = max(y, h / 2 + 1);
    scaled(count < 4 ? GUIDE_WIDE : GUIDE_BUBBLE, x, y, 314, h);
    for (int j = 0; j < count; j++)
        mid(x, y - count * 15 / 2 + j * 15, 0, INK, line[j]);
    bottomHint(hint);
}
