/* Five columns per glyph. Draw the matrix directly instead of bundling
 * a font. Narrow results use the system typeface at very small sizes. */
#ifndef AULC_LCD_H
#define AULC_LCD_H
static int digits(const AuiSurface *s, AuiRect r, const char *t, int size, unsigned ink,
                  int center) {
    static const unsigned char font[][5] = {
        {62, 81, 73, 69, 62}, {0, 66, 127, 64, 0},   {98, 81, 73, 73, 70},
        {34, 65, 73, 73, 54}, {24, 20, 18, 127, 16}, {39, 69, 69, 69, 57},
        {60, 74, 73, 73, 48}, {1, 113, 9, 5, 3},     {54, 73, 73, 73, 54},
        {6, 73, 73, 41, 30},  {0, 96, 96, 0, 0},     {8, 8, 8, 8, 8},
        {8, 8, 62, 8, 8},     {20, 20, 20, 20, 20},  {99, 20, 8, 20, 99},
        {3, 4, 120, 4, 3},    {97, 81, 73, 69, 67},  {0},
        {56, 84, 84, 84, 24}};
    const char *map = "0123456789.-+=XYZ e";
    int n = (int)strlen(t), h = min(size * 4 / 5, r.h);
    if (!n)
        return 0;
    for (int i = 0; i < n; ++i)
        if (!strchr(map, t[i]))
            return 0;
    int width = min(r.w / n, h * 6 / 7);
    if (width < 10)
        return 0;
    h = min(h, width * 8 / 6);
    int x = r.x + (r.w - width * n) / (center ? 2 : 1), y = r.y + (r.h - h) / 2;
    int gap = width >= 23;
    for (int i = 0; i < n; i++, x += width) {
        const unsigned char *bits = font[strchr(map, t[i]) - map];
        for (int j = 0; j < 5; j++)
            for (int k = 0; k < 7; k++)
                if (bits[j] & (1 << k)) {
                    int l = (2 * j + 1) * width / 12, a = k * h / 7;
                    aui_round(s,
                              &(AuiRect){x + l, y + a, (2 * j + 3) * width / 12 - l - gap,
                                         (k + 1) * h / 7 - a - gap},
                              0, ink);
                }
    }
    return 1;
}
#endif
