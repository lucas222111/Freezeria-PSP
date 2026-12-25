/* Cup.setupBlendingAnimation stacks transparent ingredients over opaque syrup.
   The exported tiles are 200 Flash units square, stored at half resolution. */
enum { TILE_SIDE = 100, TILE_AREA = TILE_SIDE * TILE_SIDE };

static void unpackMix(Color *dst, int frame, int overlay) {
    const unsigned char *p = mixRuns + mixFrames[frame][0];
    const unsigned char *end = mixRuns + mixFrames[frame + 1][0];
    const Color *colors = mixPalette + mixFrames[frame][1];
    while (p < end) {
        int n = *p++;
        Color c = colors[*p++];
        unsigned alpha = c >> 24;
        if (!overlay || alpha == 255) {
            while (n--)
                *dst++ = c;
        } else if (!alpha)
            dst += n;
        else {
            while (n--) {
                *dst = blend(*dst, c, alpha);
                dst++;
            }
        }
    }
}

static int blendFrame(int time, int count) {
    return time * (count - 1) / AS_TOTAL_TIME_BLENDING;
}

static const Color *mixTexture(const Ticket *t) {
    /* Cache by ticket, since a cup can move between stations and motors. */
    static Color tiles[8][TILE_AREA];
    static int last[8];
    int slot = 0;
    for (int i = 0; i < 8; i++)
        if (t == jobs + i)
            slot = i;
    int first = syrupFirst[t->syrup];
    int syrup = first + blendFrame(t->blend, syrupFirst[t->syrup + 1] - first);
    int pieces = t->mix * 5 + blendFrame(t->blend, 5);
    int key = pieces * 128 + syrup;
    if (last[slot] != key) {
        unpackMix(tiles[slot], syrup, 0);
        unpackMix(tiles[slot], pieces, 1);
        last[slot] = key;
    }
    return tiles[slot];
}

/* The holder starts 100 Flash units to the right of the cup center.
   Each tick it moves left by five units. A second tile follows seamlessly. */
static void mixColumns(int *columns, int w, int scroll) {
    for (int i = -w / 2; i <= w / 2; i++) {
        int u = ((i + w / 2) * 60 + w / 2) / w - 80 + scroll * 5 / 2;
        while (u >= TILE_SIDE)
            u -= TILE_SIDE;
        columns[i] = u;
    }
}
