#include "calc.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void keys(Calc *c, const char *s) {
    while (*s) calc_key(c, *s++);
}

static void check(const char *s, const char *display, const char *history) {
    Calc c = {0};
    char d[64], h[96];
    keys(&c, s);
    calc_display(&c, d, sizeof d);
    calc_history(&c, h, sizeof h);
    if (strcmp(d, display) || (history && strcmp(h, history))) {
        fprintf(stderr, "keys [%s] got [%s] [%s], expected [%s] [%s]\n",
                s, d, h, display, history ? history : "*");
        assert(0);
    }
}

#ifdef AULC_SCI
static void sci(const char *before, int op, int deg, const char *after,
                const char *display, const char *history) {
    Calc c = {0};
    char d[64], h[96];
    keys(&c, before);
    calc_science(&c, op, deg);
    keys(&c, after);
    calc_display(&c, d, sizeof d);
    calc_history(&c, h, sizeof h);
    if (strcmp(d, display) || (history && strcmp(h, history))) {
        fprintf(stderr, "%s [%d] %s got [%s] [%s], expected [%s] [%s]\n",
                before, op, after, d, h, display, history ? history : "*");
        assert(0);
    }
}

static void science(void) {
    sci("30", SC_SIN, 1, "", "0.5", "sin(30°)");
    sci("~90", SC_COS, 1, "", "0", "cos(-90°)");
    sci("~45", SC_TAN, 1, "", "-1", NULL);
    sci("270", SC_TAN, 1, "", "无效输入", NULL);
    sci("1", SC_SIN, 0, "", "0.841470984807897", "sin(1)");
    sci("1", SC_COS, 0, "", "0.54030230586814", NULL);
    sci(".5", SC_ASIN, 1, "", "30", NULL);
    sci("~1", SC_ACOS, 1, "", "180", NULL);
    sci("1", SC_ATAN, 0, "", "0.785398163397448", NULL);
    sci("2", SC_ASIN, 0, "", "无效输入", NULL);
    sci("~2", SC_ACOS, 0, "", "无效输入", NULL);
    sci("1000", SC_LOG, 0, "", "3", "log(1000)");
    sci("0", SC_LN, 0, "", "无效输入", NULL);
    sci("~1", SC_LOG, 0, "7", "7", "");
    sci("1", SC_EXP, 0, "", "2.71828182845905", NULL);
    sci("1000", SC_EXP, 0, "", "数值溢出", NULL);
    sci("~9", SC_SQRT, 0, "", "无效输入", NULL);
    sci("~9", SC_SQRT, 0, "C", "0", "");
    sci("2+9", SC_SQRT, 0, "", "3", "2 + sqrt(9)");
    sci("2+9", SC_SQRT, 0, "=", "5", "2 + 3 =");
    sci("2+9", SC_SQRT, 0, "4=", "6", "2 + 4 =");
    sci("2+3=", SC_SQUARE, 0, "=", "25", "sqr(5)");
    sci("~3", SC_SQUARE, 0, "+2=", "11", "9 + 2 =");
    sci("2", SC_POW, 0, "3==", "512", "8 ^ 3 =");
    sci("5+4", SC_POW, 0, ".5=", "3", "9 ^ 0.5 =");
    sci("4", SC_POW, 0, "~.5=", "0.5", "4 ^ -0.5 =");
    sci("~2", SC_POW, 0, "3=", "-8", "-2 ^ 3 =");
    sci("~2", SC_POW, 0, ".5=", "无效输入", NULL);
    sci("0", SC_POW, 0, "~1=", "不能除以零", NULL);
    sci("10", SC_POW, 0, "309=", "数值溢出", NULL);
    sci("8", SC_RECIP, 0, "", "0.125", "1/(8)");
    sci("0", SC_RECIP, 0, "", "不能除以零", NULL);
    sci("0", SC_FACT, 0, "", "1", NULL);
    sci("6", SC_FACT, 0, "", "720", NULL);
    sci("2.1", SC_FACT, 0, "", "无效输入", NULL);
    sci("~2", SC_FACT, 0, "", "无效输入", NULL);
    sci("171", SC_FACT, 0, "", "数值溢出", NULL);
    sci("2*", SC_PI, 0, "", "3.14159265358979", "2 × π");
    sci("2*", SC_PI, 0, "=", "6.28318530717959", NULL);
    sci("2", SC_E, 0, "3", "3", "");
    sci("~2", SC_ABS, 0, "", "2", "abs(-2)");
    sci("~3", SC_CUBE, 0, "", "-27", NULL);
    sci("~27", SC_CBRT, 0, "", "-3", NULL);
    sci("7.5", SC_MOD, 0, "2.25=", "0.75", "7.5 mod 2.25 =");
    sci("~7.5", SC_MOD, 0, "~2=", "-1.5", NULL);
    sci("1.2", SC_MOD, 0, ".1=", "0", NULL);
    sci("5", SC_MOD, 0, "0=", "不能除以零", NULL);
    sci("2+", SC_POW, 0, "4=", "16", "2 ^ 4 =");
    sci("12", SC_MOD+1, 0, "3", "123", "");
    Calc c = {0};
    calc_science(&c, SC_PI, 0);
    calc_science(&c, SC_SIN, 0);
    assert(!c.error && c.value == 0);
    calc_science(&c, SC_PI, 0);
    keys(&c, "/2=");
    calc_science(&c, SC_TAN, 0);
    assert(c.error);
    keys(&c, "C");
    calc_science(&c, SC_E, 0);
    calc_science(&c, SC_LN, 0);
    char d[32];
    calc_display(&c, d, sizeof d);
    assert(!strcmp(d, "1"));
}
#endif

int main(void) {
#ifdef AULC_SCI
    science();
#endif
    check("", "0", "");
    check("128*", "128", "128 ×");
    check("128*32=", "4096", "128 × 32 =");
    check("2+3*4=", "20", "5 × 4 =");
    check("24+-*2=", "48", "24 × 2 =");
    check("5+==", "15", "10 + 5 =");
    check("2+3===", "11", "8 + 3 =");
    check("9/3==", "1", "3 ÷ 3 =");
    check("2+3=4=", "4", "");
    check("12.30B", "12.3", "");
    check("12.30BB", "12.", "");
    check("12.30BBB", "12", "");
    check("~9BB", "0", "");
    check("1..2.3", "1.23", "");
    check("0000..", "0.", "");
    check("~.1", "-0.1", "");
    check(".5~~", "0.5", "");
    check("4*~3=", "-12", "4 × -3 =");
    check("4*~3=~", "12", "");
    check("1?2!3", "123", "");
    check("1234567890123456", "123456789012345", "");
    check("~.1234567890123456", "-0.123456789012345", "");
    check("200+10%", "20", "200 + 10%");
    check("200+10%=", "220", "200 + 20 =");
    check("200-10%=", "180", "200 − 20 =");
    check("200*10%=", "20", "200 × 0.1 =");
    check("200/10%=", "2000", "200 ÷ 0.1 =");
    check("50%", "0.5", "50%");
    check("50%+1=", "1.5", "0.5 + 1 =");
    check("0.1+0.2=", "0.3", "0.1 + 0.2 =");
    check(".1+.2-.3=", "0", "0.3 − 0.3 =");
    check("1/3*3=", "1", NULL);
    check("1/10000000000-0=", "1e-10", NULL);
    check("1/0=", "不能除以零", "1 ÷ 0 =");
    check("1/0=+=", "不能除以零", "1 ÷ 0 =");
    check("1/0=C", "0", "");
    check("1/0=B", "0", "");
    check("1/0=.2", "0.2", "");
    check("1/0=9+1=", "10", "9 + 1 =");
    check("999999999999999*=====================", "数值溢出", NULL);
    check("999999999999999*=====================C", "0", "");

    Calc c = {0};
    keys(&c, "1/0=");
    char small[8] = "!!!!!!!";
    calc_display(&c, NULL, 0);
    calc_history(&c, NULL, 0);
    calc_display(&c, small, 6);
    assert(!strcmp(small, "不") && small[6] == '!');
    calc_history(&c, small, 4);
    assert(!strcmp(small, "1 "));
    calc_history(&c, small, 1);
    assert(!*small);
    /* Exercise transitions with long key streams under ASan/UBSan. */
    const char all[] = "0123456789.+-*/=%~CB";
    unsigned seed = 314159;
    for (unsigned i = 0; i < 50000; ++i) {
        seed = 1664525u * seed + 1013904223u;
#ifdef AULC_SCI
        if (!(seed & 7)) calc_science(&c, SC_SIN + (seed >> 8) % (SC_MOD-SC_SIN+1), seed >> 31);
        else
#endif
        calc_key(&c, all[(seed >> 8) % (sizeof all - 1)]);
        char d[32], h[80];
        calc_display(&c, d, sizeof d);
        calc_history(&c, h, sizeof h);
        assert(d[0] && memchr(d, 0, sizeof d) && memchr(h, 0, sizeof h));
    }
    puts("calculator tests passed");
    return 0;
}
