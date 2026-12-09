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

int main(void) {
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
        calc_key(&c, all[(seed >> 8) % (sizeof all - 1)]);
        char d[32], h[80];
        calc_display(&c, d, sizeof d);
        calc_history(&c, h, sizeof h);
        assert(d[0] && memchr(d, 0, sizeof d) && memchr(h, 0, sizeof h));
    }
    puts("calculator tests passed");
    return 0;
}
