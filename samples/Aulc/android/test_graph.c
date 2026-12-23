/* NativeActivity input and raster tests. Use the NDK aarch64 compiler,
 * the static aUILib archive and a qemu-aarch64 userspace runner.
 * JNI text rendering is replaced by a recording stub. */
#include "android/app.c"
#include <assert.h>
#include <float.h>
#include <stdio.h>

static App *app;
#define M (app->m)
#define F (app->m.f)
#define S (app->m.f.edit.input)
static AuiSurface screen;
static int frames, taps, labels, restores, activity;
static unsigned int pix[(2700 + 16) * 1540];

static char texts[240][128];
static int ntext;
static int has(const char *what) {
    for (int i = 0; i < ntext; i++)
        if (!strcmp(what, texts[i]))
            return 1;
    return 0;
}
static void check(int ok, const char *test) {
    if (!ok) {
        fprintf(stderr, "FAIL %s: %dx%d frame %d tap %d", test, screen.width, screen.height, frames,
                taps);
        if (app)
            fprintf(stderr, " mode %d panel %d error %d input [%s] caret %d output [%s]", M.mode,
                    M.panel, F.error, S, F.caret, F.output);
        fprintf(stderr, "\n");
        exit(1);
    }
}
void *aui_android_data(void *a) {
    return app;
}
void aui_android_set_data(void *a, void *data) {
    app = data;
}
int aui_android_label(void *a, const AuiSurface *s, const AuiRect *r, const char *t,
                      const AuiFont *f) {
    check(a == &activity && s->stride == screen.stride && s->pixels >= screen.pixels &&
              s->pixels < screen.pixels + s->stride * screen.height,
          "JNI label buffer");
    check(t && *t && strlen(t) < 512 && f->size > 0, "JNI label text");
    if (ntext < 240)
        snprintf(texts[ntext++], 128, "%s", t);

    labels++;
    return 1;
}
static intptr_t callback(int type, void *data, size_t size) {
    return aui_android_event(&activity, type, data, size);
}
int aui_android_draw(void *a) {
    check(a == &activity, "wrong activity");
    ntext = 0;
    callback(AUI_ANDROID_DRAW, &screen, sizeof screen);
    for (int i = 0; i < COUNT; i++) {
        AuiRect r = app->r[i];
        if (r.w <= 0 || r.h <= 0)
            continue;
        check(r.x >= 0 && r.y >= 0 && r.x + r.w <= screen.width && r.y + r.h <= screen.height,
              "out of bounds rect");
        check(aui_hit(app->r, COUNT, r.x + r.w / 2, r.y + r.h / 2) == i + 1, "overlapping keys");
    }
    for (int y = -1; y <= screen.height; y++) {
        unsigned int *p = screen.pixels + screen.stride * y;
        for (int j = y == -1 || y == screen.height ? 0 : screen.width; j < screen.stride; j++)
            check(p[j] == 0xbcbcbcbcu, "raster writes into padding");
    }
    check(F.caret >= 0 && F.caret <= (int)strlen(S) && strlen(S) < sizeof F.edit.input,
          "invalid caret");
    frames++;
    return 1;
}
static void size(int w, int h) {
    int stride = w + 7;
    assert(stride * (h + 2) <= sizeof pix / sizeof *pix);
    memset(pix, 0xbc, sizeof(*pix) * stride * (h + 2));
    screen = (AuiSurface){pix + stride, w, h, stride};
    AuiAndroidContent rect = {0, 25, w, h - 20};
    callback(AUI_ANDROID_CONTENT, &rect, sizeof rect);
    aui_android_draw(&activity);
}
static void sizes(void) {
    static int dims[][2] = {{320, 480},   {480, 320},   {390, 844},   {844, 390}, {800, 800},
                            {1920, 1080}, {1080, 2400}, {1200, 1920}, {360, 760}};
    for (unsigned j = 0; j < sizeof dims / sizeof *dims; j++)
        size(dims[j][0], dims[j][1]);
}
static void restore(void) {
    size_t n = 0;
    void *state = (void *)callback(AUI_ANDROID_SAVE, &n, sizeof n);
    check(state && n == sizeof(Model), "save");
    callback(AUI_ANDROID_DESTROY, NULL, 0);
    check(!app, "destroy");
    callback(AUI_ANDROID_CREATE, state, n);
    check(app && !memcmp(&M, state, n), "restore");
    free(state);
    restores++;
    size(screen.width, screen.height);
}
static void at(int x, int y) {
    for (int i = 0; i < 2; i++) {
        AuiTouchEvent e = {.kind = i ? AUI_TOUCH_UP : AUI_TOUCH_DOWN,
                           .id = 153,
                           .x = x,
                           .y = y,
                           .slop = 5,
                           .time_ms = 100 + taps * 150 + i * 77};
        intptr_t ret = callback(AUI_ANDROID_TOUCH, &e, sizeof e);
        check(ret & AUI_ANDROID_HANDLED, "touch not handled");
        if (ret & AUI_ANDROID_REDRAW)
            aui_android_draw(&activity);
    }
    taps++;
}
static void tap(int i) {
    AuiRect r = app->r[i];
    if (r.w <= 0 || r.h <= 0)
        fprintf(stderr, "inactive key %d\n", i);
    check(r.w > 0 && r.h > 0, "inactive key");
    at(r.x + r.w / 2, r.y + r.h / 2);
}
#define T(...)                                                                                     \
    do {                                                                                           \
        int keys[] = {__VA_ARGS__};                                                                \
        for (unsigned i = 0; i < sizeof keys / sizeof *keys; i++)                                  \
            tap(keys[i]);                                                                          \
    } while (0)
static void eq(const char *input) {
    check(!strcmp(S, input), input);
}
static void scalar(double want) {
    check(!F.error && F.done && fabs(want - F.result) < 1e-9 * (1 + fabs(want)), "arithmetic");
}
static void basic(void) {
    sizes();
    T(ONE, FRACTION, TWO, RIGHT, PLUS, ROOT, NINE, EQUAL);
    scalar(3.5);
    restore();
    scalar(3.5);
    T(AC, SHIFT, TWO, VAR_X, SQUARE, RIGHT, ZERO, RIGHT, THREE, EQUAL);
    scalar(9);
    T(AC, SHIFT, ONE, VAR_X, SQUARE, RIGHT, THREE, EQUAL);
    scalar(6);
    T(AC, SHIFT, THREE, VAR_X, RIGHT, ONE, RIGHT, ONE, ZERO, ZERO, EQUAL);
    scalar(5050);
    T(AC, MODE, EQN, TWO, VAR_X, PLUS, VAR_Y, EQ_SIGN, FIVE, NEW_LINE, VAR_X, MINUS, VAR_Y, EQ_SIGN,
      ONE, SOLVE);
    eq("2X+Y=5;X-Y=1");
    check(F.done && !F.error && F.vars[0] == 2 && F.vars[1] == 1, "2x2 system");
    restore();
    T(AC, MODE, STAT, ONE, EQUAL, TWO, EQUAL, THREE, EQUAL, SOLVE);
    double v[12];
    statistics(&M, v);
    check(M.panel && v[1] == 2 && v[10] == 2, "mean and median");
    restore();
    T(AUX0, AUX1, AUX5);
    check(!M.n, "stats clear");
    T(MODE, BASE, 0, 14, 14);
    check(prog_value(&M.p) == 255, "HEX FF");
    T(MODE, CALC, AC, ONE, PLUS, TWO, EQUAL);
    scalar(3);
    T(AC, MODE, TABLE, VAR_X, SQUARE, EQUAL);
    check(M.mode == TABLE && M.panel, "table");
    T(AUX4);
    check(M.mode == GRAPH && M.panel && app->r[PLOT].w, "graph");
    sizes();
    restore();
    T(AUX3, AUX2, AUX1, AUX0, AUX6, AUX7);
    check(!M.cursor && !M.vertical && !M.zoom, "movement");
    T(AUX5);
    check(!M.panel, "keyboard");
    T(AC);
    puts("Real ARM64 callback smoke checks passed for science, equations, stats, programmer, table "
         "and graph.");
}

static int unit(void) {
    AuiRect r = app->r[PLOT];
    check(r.w > 0 && r.h > 0, "missing plot");
    return max(1, min(r.w, r.h) / 12);
}
static unsigned pixAt(int x, int y) {
    return screen.pixels[y * screen.stride + x];
}
static unsigned isink(unsigned p) {
    if (p == 0xff192b20 || p == 0xffc6f7d0)
        return 0;
    const unsigned inks[] = {0xff00564d, 0xff9d3822, 0xff4c3686,
                             0xff7af6d4, 0xffffb268, 0xffcfadff};
    int best = 3 * 55 * 55;
    unsigned which = 0;
    for (int i = M.dark * 3; i < (M.dark + 1) * 3; i++) {
        int sum = 0;
        for (int j = 0; j < 3; j++) {
            int d = (int)((p >> (j * 8)) & 255) - (int)((inks[i] >> (j * 8)) & 255);
            sum += d * d;
        }
        if (sum < best) {
            best = sum;
            which = inks[i];
        }
    }
    return which;
}
static unsigned inkNear(double x, double y, int radius) {
    AuiRect r = app->r[PLOT];
    int x0 = r.x + r.w / 2 + (int)round((ldexp(x, -M.zoom) - M.cursor) * unit());
    int y0 = r.y + r.h / 2 - (int)round((ldexp(y, -M.zoom) - M.vertical) * unit());
    for (int j = max(r.y, y0 - radius); j <= min(r.y + r.h - 1, y0 + radius); j++)
        for (int i = max(r.x, x0 - radius); i <= min(r.x + r.w - 1, x0 + radius); i++) {
            unsigned p = pixAt(i, j);
            if (isink(p))
                return isink(p);
        }
    return 0;
}
static void expected(double x, double y) {
    unsigned pix = inkNear(x, y, 3);
    if (!pix)
        fprintf(stderr, "missing point (%.3f,%.3f) unit %d, zoom %d pan %d,%d\n", x, y, unit(),
                M.zoom, M.cursor, M.vertical);
    if (!pix) {
        AuiRect r = app->r[PLOT];
        int maxx = 0, minx = 100000, maxy = 0, miny = 100000, count = 0;
        for (int py = 0; py < r.h; py++)
            for (int px = 0; px < r.w; px++) {
                unsigned p = pixAt(r.x + px, r.y + py);
                if (isink(p)) {
                    count++;
                    minx = min(minx, px);
                    maxx = max(maxx, px);
                    miny = min(miny, py);
                    maxy = max(maxy, py);
                }
            }
        fprintf(stderr, "plot %d,%d %d x %d, ink (%d,%d) - (%d,%d) n %d\n", r.x, r.y, r.w, r.h,
                minx, miny, maxx, maxy, count);
        for (int py = r.h / 2 - 20; py < r.h / 2; py++) {
            fprintf(stderr, "row %d: ", py);
            for (int px = 0; px < r.w; px++)
                if (isink(pixAt(r.x + px, r.y + py)))
                    fprintf(stderr, "%d ", px);
            fprintf(stderr, "\n");
        }
    }
    check(pix != 0, "curve missing");
}
static void circle(void) {
    for (int j = 0; j < 32; j++) {
        double angle = (j + 0.5) * 6.283185307179586 / 32;
        expected(5 * cos(angle), 5 * sin(angle));
    }
}
static void open_plot(void) {
    check(M.mode == GRAPH && M.panel && app->r[PLOT].h > 0, "graph did not open");
    static double saved[3] = {2, 1, 0};
    for (int i = 0; i < 3; i++)
        check(F.vars[i] == saved[i], "graph changed stored variables");
}
static void graphs(void) {
    check(has("=") && has("换行") && has("绘图"), "graph labels");
    T(VAR_Y, EQ_SIGN, VAR_X, EQUAL);
    eq("Y=X");
    open_plot();
    expected(1.5, 1.5);
    expected(-1.5, -1.5);
    check(!inkNear(1.5, -1.5, 2), "wrong diagonal");
    restore();
    open_plot();
    expected(1.5, 1.5);
    T(AUX5, AC, VAR_X, SQUARE, PLUS, VAR_Y, SQUARE, EQ_SIGN, TWO, FIVE, SOLVE);
    eq("X^(2)+Y^(2)=25");
    open_plot();
    circle();
    T(AUX4);
    check(M.panel && M.mode == TABLE, "implicit table");
    check(has("±4") && has("±5") && has("Y1"), "table ordinates");
    restore();
    T(AUX4);
    open_plot();
    circle();
    T(AUX2);
    check(M.zoom == 1, "zoom out");
    circle();
    T(AUX0, AUX6);
    check(M.cursor == -1 && M.vertical == 1, "pan");
    circle();
    restore();
    open_plot();
    circle();
    T(AUX1, AUX7, AUX3);
    check(!M.cursor && !M.vertical && !M.zoom, "inverse zoom pan");
    circle();
    T(AUX5, NEW_LINE, VAR_Y, EQ_SIGN, VAR_X, NEW_LINE, VAR_Y, EQ_SIGN, MINUS, VAR_X, EQUAL);
    eq("X^(2)+Y^(2)=25;Y=X;Y=-X");
    open_plot();
    circle();
    expected(1.7, 1.7);
    expected(-1.7, 1.7);
    unsigned ink1 = inkNear(3, 4, 3), ink2 = inkNear(1.7, 1.7, 3), ink3 = inkNear(-1.7, 1.7, 3);
    printf("colors %x %x %x\n", ink1, ink2, ink3);
    check(ink1 == 0xff00564d && ink2 == 0xff9d3822 && ink3 == 0xff4c3686, "day row colors");
    T(AUX4);
    check(M.panel && M.mode == TABLE, "multi table");
    check(has("Y1") && has("Y2") && has("Y3") && has("±4"), "table columns");
    restore();
    T(AUX4);
    open_plot();
    circle();
    {
        static int dims[][2] = {{320, 480},   {480, 320},   {390, 844},   {844, 390}, {800, 800},
                                {1920, 1080}, {1080, 2400}, {1200, 1920}, {360, 760}};
        for (unsigned j = 0; j < sizeof dims / sizeof *dims; j++) {
            size(dims[j][0], dims[j][1]);
            circle();
            expected(1.7, 1.7);
            expected(-1.7, 1.7);
        }
    }
    restore();
    open_plot();
    circle();
    expected(1.7, 1.7);
    expected(-1.7, 1.7);
    T(THEME);
    circle();
    expected(1.7, 1.7);
    expected(-1.7, 1.7);
    check(inkNear(3, 4, 3) == 0xff7af6d4 && inkNear(1.7, 1.7, 3) == 0xffffb268 &&
              inkNear(-1.7, 1.7, 3) == 0xffcfadff,
          "night row colors");
    T(THEME, AUX5, AC, VAR_X, EQ_SIGN, TWO, EQUAL);
    open_plot();
    expected(2, 1.5);
    expected(2, -1.5);
    check(!inkNear(-2, 1.5, 2), "unexpected reflected segment");
    T(AUX5, AC, TWO, VAR_X, PLUS, VAR_Y, EQ_SIGN, FIVE, NEW_LINE, VAR_X, MINUS, VAR_Y, EQ_SIGN, ONE,
      EQUAL);
    open_plot();
    expected(1.5, 2);
    expected(2.25, 1.25);
    expected(2, 1);
    T(AUX5, AC, VAR_Y, EQ_SIGN, EQUAL);
    check(!M.panel, "accepted missing rhs");
    T(AC, VAR_Y, EQ_SIGN, VAR_X, NEW_LINE, EQUAL);
    check(!M.panel, "accepted empty final row");
    T(AC, VAR_Y, EQ_SIGN, ONE, OVER, VAR_X, EQUAL);
    open_plot();
    expected(2, .5);
    expected(-2, -.5);
    check(!inkNear(0, 0, 3), "asymptote drawn through zero");
    T(AUX5, AC, VAR_X, SQUARE, NEW_LINE, VAR_X, NEW_LINE, MINUS, VAR_X, EQUAL);
    open_plot();
    expected(1.5, 2.25);
    expected(1.5, 1.5);
    expected(1.5, -1.5);
    AuiRect r = app->r[PLOT];
    at(r.x + r.w / 2 + 3 * unit(), r.y + r.h / 2);
    check(M.cursor == 3, "plot tap");
    T(AUX6, AUX2, AUX5, SHIFT);
    check(has("复位") && has("列表"), "graph SHIFT labels");
    T(EQ_SIGN);
    check(M.cursor == 0 && M.vertical == 0 && M.zoom == 0, "shift reset");
    eq("X^(2);X;-X");
    T(SHIFT, NEW_LINE);
    check(M.mode == TABLE, "shift to table");
    eq("X^(2);X;-X");
    T(SHIFT, NEW_LINE);
    check(M.mode == GRAPH, "shift to graph");
    eq("X^(2);X;-X");
    T(AC, VAR_X, SQUARE, EQ_SIGN, ZERO, SOLVE);
    open_plot();
    expected(0, 1.5);
    expected(0, -1.5);
    T(AUX5, AC, VAR_Y, EQ_SIGN, ROOT, VAR_X, MINUS, ONE, CLOSE, PLUS, EQUAL);
    check(!M.panel, "domain-hidden trailing plus");
    T(DEL, EQUAL);
    open_plot();
    expected(3, sqrt(2));
    T(AUX5, AC, VAR_Y, EQ_SIGN, VAR_X, NEW_LINE, VAR_Y, EQ_SIGN, PLUS, EQUAL);
    check(!M.panel && strstr(F.output, "2"), "incorrect failing row");
    T(AC, MODE, EQN, VAR_X, SQUARE, PLUS, VAR_Y, SQUARE, EQ_SIGN, TWO, FIVE, MODE, GRAPH, EQUAL);
    open_plot();
    circle();
    eq("X^(2)+Y^(2)=25");
    T(AUX5, AC, MODE, CALC, VAR_X, PLUS, VAR_Y, EQUAL);
    scalar(3);
    puts("Passed implicit, explicit and simultaneous graph taps.");
}

static void status(int code, const char *expected) {
    check(F.error == code, "status code");
    if (expected)
        check(!strcmp(expected, F.output), expected);
}
static void solve_taps(void) {
    T(MODE, EQN, AC, VAR_X, PLUS, VAR_Y, EQ_SIGN, FIVE, EQUAL);
    status(EQ_MANY, "X=5-Y");
    check(has("代 X") && has("代 Y") && has("重置") && has("编辑"), "bind labels");
    check(!app->r[VAR_Z].w, "absent variable Z must be disabled");
    check(F.vars[0] == 2 && F.vars[1] == 1, "preserve memory");
    restore();
    sizes();
    T(VAR_Y);
    check(M.binding == 'Y' && has("取消") && has("代入"), "Y binding editor");
    T(ONE, OVER, ZERO, EQUAL);
    check(M.binding == 'Y' && F.error == EXPR_DIV_ZERO, "bad expression rejected");
    T(NEW_LINE);
    eq("");
    T(TWO);
    restore();
    check(M.binding == 'Y', "restore Y binding");
    T(EQUAL);
    status(0, "X=3  Y=2");
    eq("X+Y=5");
    check(F.vars[0] == 3 && F.vars[1] == 2 && F.edit.fixed.mask == 2, "store solved pair");
    T(VAR_Y, THREE, EQ_SIGN);
    status(0, "X=3  Y=2");
    T(VAR_Y, FOUR);
    check(callback(AUI_ANDROID_BACK, NULL, 0) == AUI_ANDROID_HANDLED, "back to fixed");
    status(0, "X=3  Y=2");
    T(VAR_Y, ONE, FRACTION, TWO, SOLVE);
    status(0, "X=4.5  Y=0.5");
    T(NEW_LINE);
    status(EQ_MANY, "X=5-Y");
    check(!F.edit.fixed.mask, "clear assignments");
    T(EQ_SIGN, NEW_LINE, VAR_Y, EQ_SIGN, TWO, SOLVE);
    status(0, "X=3  Y=2");
    T(AC, VAR_X, PLUS, VAR_Y, PLUS, VAR_Z, EQ_SIGN, SIX, SOLVE);
    status(EQ_MANY, "X=6-Y-Z");
    T(VAR_Y, TWO, SOLVE);
    status(EQ_MANY, "X=4-Z  Y=2");
    restore();
    T(VAR_Z, ONE, SOLVE);
    status(0, "X=3  Y=2  Z=1");
    T(VAR_X, FIVE, SOLVE);
    status(EQ_NONE, NULL);
    T(VAR_X, THREE, SOLVE);
    status(0, "X=3  Y=2  Z=1");
    T(AC, VAR_X, SQUARE, PLUS, VAR_Y, SQUARE, EQ_SIGN, TWO, FIVE, SOLVE);
    status(EQ_TYPE, NULL);
    T(VAR_X, THREE, SOLVE);
    status(0, "X=3  Y1=-4  Y2=4");
    T(VAR_X, SIX, SOLVE);
    status(EQ_NONE, NULL);
    T(VAR_X, FIVE, SOLVE);
    status(0, "X=5  Y=0");
    T(AC, VAR_X, PLUS, VAR_Y, EQ_SIGN, FIVE, NEW_LINE, TWO, VAR_X, PLUS, TWO, VAR_Y, EQ_SIGN, ONE,
      ZERO, SOLVE);
    status(EQ_MANY, "X=5-Y");
    T(VAR_X, FOUR, EQUAL);
    status(0, "X=4  Y=1");
    T(AC, VAR_X, PLUS, VAR_Y, EQ_SIGN, FIVE, NEW_LINE, TWO, VAR_X, PLUS, TWO, VAR_Y, EQ_SIGN, ONE,
      ONE, SOLVE);
    status(EQ_NONE, NULL);
    T(AC, MODE, CALC, VAR_X, PLUS, VAR_Y, EQ_SIGN, FIVE, EQUAL);
    status(EQ_MANY, "X=5-Y");
    T(VAR_X, THREE, PLUS, ONE, EQUAL);
    status(0, "X=4  Y=1");
    puts("Substitution taps passed");
}

int main(void) {
    setvbuf(stdout, NULL, _IONBF, 0);
    callback(AUI_ANDROID_CREATE, NULL, 0);
    check(app != NULL, "create");
    basic();
    graphs();
    solve_taps();
    callback(AUI_ANDROID_DESTROY, NULL, 0);
    check(app == NULL, "destroy");
    printf("PASS. %d taps, %d frames, %d JNI mock labels, %d restores, 9 sizes.\n", taps, frames,
           labels, restores);
}
