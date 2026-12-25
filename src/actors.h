static int propVariant;
static Color servedCup[70][34];
// Customer.cupholder sits between the forearm and the fingers in the Flash display list.
// Cup.moveToGiveOrder places the base 301 authoring units below that registration point.
static void heldSundae(const struct Placement *q, int cx, int feet, float scale) {
    int left = cx - 17 + (int)(scale * (q->x / 16.f - 79 + 301 * q->b / 4096.f));
    int top = feet - 70 + (int)(scale * (q->y / 16.f - 323 + 301 * q->d / 4096.f));
    for (int j = max(0, -top); j < min(70, 272 - top); j++)
        for (int i = max(0, -left); i < min(34, 480 - left); i++) {
            Color c = servedCup[j][i];
            if (c) {
                Color *d = &screen[top + j][left + i];
                *d = (c >> 24) == 255 ? c : blend(*d, c, c >> 24);
            }
        }
}
/* Flash registration points are in stage pixels. Body-part textures are half size.
   Invert the placement once, then step through the source with fixed point arithmetic. */
static void actor(int who, int pose, int cx, int feet, int height) {
    int frameNo = pose - 1;
    float scale = abs(height) / 330.0f, flip = height < 0 ? -1.f : 1.f;
    for (int n = offsets[frameNo]; n < offsets[frameNo + 1]; n++) {
        const struct Placement *q = placements + n;
        if (q->key == CUP_ANCHOR) {
            if (state == RESULT && cupCached)
                heldSundae(q, cx, feet, scale);
            continue;
        }
        int piece = costumes[who][q->key];
        if (piece == prop636[0])
            piece = prop636[propVariant];
        if (piece == prop640[0])
            piece = prop640[propVariant];
        const struct Part *p = part + piece;
        if (!p->image)
            continue;
        Image t = images[p->image];
        const uint16_t *pixels = (const uint16_t *)(pack + t.offset);
        float a = q->a * (scale / 2048) * flip, b = q->b * (scale / 2048) * flip;
        float c = q->c * (scale / 2048), d = q->d * (scale / 2048);
        float det = a * d - b * c;
        if (det < 0.002f && det > -.002f)
            continue;
        float x = cx + flip * scale * (q->x / 16.f - 79) + (a * p->x + b * p->y) * .5f;
        float y = feet + scale * (q->y / 16.f - 323) + (c * p->x + d * p->y) * .5f;
        int ax = a * t.w, bx = b * t.h, ay = c * t.w, by = d * t.h;
        int x0 = max(0, (int)x + min(0, ax) + min(0, bx) - 3),
            x1 = min(480, (int)x + max(0, ax) + max(0, bx) + 4);
        int y0 = max(0, (int)y + min(0, ay) + min(0, by) - 3),
            y1 = min(272, (int)y + max(0, ay) + max(0, by) + 4);
        float k = 4096.f / det;
        int du = d * k, dv = -c * k, su = -b * k, sv = a * k;
        int u0 = (x0 + .5f - x) * du + (y0 + .5f - y) * su,
            v0 = (x0 + .5f - x) * dv + (y0 + .5f - y) * sv;
        for (int j = y0; j < y1; j++, u0 += su, v0 += sv) {
            int u = u0, v = v0;
            for (int i = x0; i < x1; i++, u += du, v += dv) {
                if (((unsigned)u >> 12) >= (unsigned)t.w || ((unsigned)v >> 12) >= (unsigned)t.h)
                    continue;
                unsigned z = pixels[(v >> 12) * t.w + (u >> 12)], alpha = z >> 12;
                if (!alpha)
                    continue;
                Color col = 0xff000000u | (((z & 15) | ((z & 240) << 4) | ((z & 3840) << 8)) * 17u);
                screen[j][i] = alpha == 15 ? col : blend(screen[j][i], col, alpha * 17);
            }
        }
    }
}
static void worker(int id, int hat, int pose, int x, int bottom, int h) {
    actor(55 + hat, (id ? PENNY_START : ALBERTO_START) + pose, x, bottom, h);
}
static void idle(int id, int x, int bottom, int h) {
    actor(id, 45 + (tick + id * 13) % 277, x, bottom, h);
}
