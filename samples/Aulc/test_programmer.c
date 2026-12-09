#include "programmer.h"
#include <assert.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void keys(Program *p, const char *s) {
    while (*s) prog_key(p, *s++);
}

static void check(const Program *p, int base, const char *expected) {
    char s[65];
    prog_format(p, base, s, sizeof s);
    assert(!strcmp(s, expected));
}

static void history(const Program *p, const char *expected) {
    char s[136];
    prog_history(p, s, sizeof s);
    assert(!strcmp(s, expected));
}

static void arithmetic(const char *sequence, uint64_t value) {
    Program p = {0};
    keys(&p, sequence);
    assert(!prog_error(&p) && prog_value(&p) == value);
}

static void boundaries(void) {
    Program p = {0};
    assert(prog_base(&p) == 10 && prog_width(&p) == 64 && !prog_error(&p));
    check(&p, 0, "0");
    history(&p, "");
    keys(&p, "18446744073709551615");
    assert(prog_value(&p) == UINT64_MAX);
    check(&p, 10, "18446744073709551615");
    check(&p, PROG_HEX, "FFFFFFFFFFFFFFFF");
    check(&p, 8, "1777777777777777777777");
    check(&p, 2, "1111111111111111111111111111111111111111111111111111111111111111");
    prog_key(&p, PROG_HEX);
    prog_key(&p, PROG_BACK);
    check(&p, 0, "FFFFFFFFFFFFFFF");
    keys(&p, "F+1=");
    check(&p, 0, "0");
    history(&p, "FFFFFFFFFFFFFFFF + 1 =");
    keys(&p, "ABCDEF");
    prog_key(&p, PROG_16);
    check(&p, 0, "CDEF");
    prog_key(&p, PROG_8);
    check(&p, 0, "EF");
    prog_key(&p, PROG_64);
    check(&p, 0, "EF");
    prog_key(&p, PROG_CLEAR);
    keys(&p, "1234");
    prog_key(&p, PROG_8);
    keys(&p, "+FF=");
    check(&p, 0, "33");
    prog_key(&p, PROG_CLEAR);
    assert(prog_base(&p) == 16 && prog_width(&p) == 8);
    keys(&p, "Bc");
    check(&p, 0, "BC");
    prog_key(&p, PROG_BACK);
    check(&p, 0, "B");
    keys(&p, "C");
    prog_key(&p, PROG_BIN);
    keys(&p, "23456789aBcDeF");
    check(&p, 0, "10111100");
    prog_key(&p, PROG_OCT);
    keys(&p, "89");
    check(&p, 0, "274");
    prog_key(&p, PROG_DEC);
    check(&p, 0, "188");
    prog_key(&p, PROG_CLEAR);
    keys(&p, "256");
    check(&p, 0, "0");
    keys(&p, "1_");
    check(&p, 0, "255");
    keys(&p, "<>~");
    check(&p, 0, "128");
    keys(&p, "_");
    check(&p, 0, "128");
    prog_key(&p, PROG_CLEAR);
    keys(&p, "255*255=");
    check(&p, 0, "1");
    prog_key(&p, PROG_32);
    keys(&p, "4294967295+1=");
    check(&p, 0, "0");
}

static void operations(void) {
    arithmetic("18446744073709551616", 0);
    arithmetic("0-1=", UINT64_MAX);
    arithmetic("18446744073709551615*2=", UINT64_MAX-1);
    arithmetic("18446744073709551615/3=", UINT64_MAX/3);
    arithmetic("18446744073709551615%16=", 15);
    arithmetic("1_", UINT64_MAX);
    arithmetic("0~>", UINT64_MAX >> 1);
    arithmetic("9223372036854775808<", 0);
    arithmetic("17&13=", 1);
    arithmetic("17|13=", 29);
    arithmetic("17^13=", 28);
    arithmetic("2+3*4=", 20);
    arithmetic("1+-*3=", 3);
    arithmetic("5+==", 15);
    arithmetic("2+3===", 11);
    arithmetic("1+2<=", 5);
    arithmetic("8+2=3=", 3);
    arithmetic("4.5x?", 45);

    Program p = {0};
    prog_key(&p, PROG_HEX);
    keys(&p, "A5^");
    history(&p, "A5 XOR");
    keys(&p, "3C=");
    check(&p, 0, "99");
    history(&p, "A5 XOR 3C =");
    prog_key(&p, PROG_DEC);
    history(&p, "165 XOR 60 =");
    prog_toggle(&p, 63);
    assert(prog_value(&p) == (UINT64_C(1) << 63) + 153);
    prog_toggle(&p, 63);
    prog_toggle(&p, -1);
    prog_toggle(&p, 64);
    assert(prog_value(&p) == 153);
    history(&p, "");
    prog_key(&p, '+');
    prog_toggle(&p, 0);
    prog_key(&p, '=');
    assert(prog_value(&p) == 154);
    prog_key(&p, PROG_8);
    prog_toggle(&p, 8);
    assert(prog_value(&p) == 154);
}

static void recovery(void) {
    Program p = {0};
    prog_key(&p, PROG_BIN);
    keys(&p, "11/0=9+~");
    assert(prog_error(&p));
    check(&p, 0, "不能除以零");
    history(&p, "11 / 0 =");
    char small[8] = "!!!!!!!";
    prog_format(&p, 2, small, 6);
    assert(memchr(small, 0, 6) && small[6] == '!');
    prog_format(&p, 10, NULL, 0);
    prog_history(&p, NULL, 0);
    prog_history(&p, small, 1);
    assert(!*small);
    keys(&p, "10+1=");
    check(&p, 0, "11");
    keys(&p, "1%0+");
    assert(prog_error(&p));
    prog_key(&p, PROG_BACK);
    assert(!prog_error(&p) && prog_base(&p) == 2 && prog_value(&p) == 0);
    keys(&p, "1/0=");
    prog_key(&p, PROG_CLEAR);
    assert(!prog_error(&p));
}

static void roundtrip(void) {
    const int bases[] = {2, 8, 10, 16};
    uint64_t seed = 0x9abc;
    for (int width = PROG_8; width <= PROG_64; ++width) {
        Program p = {0};
        prog_key(&p, width);
        for (int i = 0; i < 1000; ++i) {
            seed = seed * UINT64_C(6364136223846793005) + 1;
            char text[65];
            snprintf(text, sizeof text, "%" PRIu64, seed);
            prog_key(&p, PROG_CLEAR);
            keys(&p, text);
            uint64_t expected = seed & (UINT64_MAX >> (64 - prog_width(&p)));
            for (int j = 0; j < 4; ++j) {
                prog_format(&p, bases[j], text, sizeof text);
                char *end;
                assert(strtoull(text, &end, bases[j]) == expected && *text && !*end);
            }
        }
    }
}

int main(void) {
    boundaries();
    operations();
    recovery();
    roundtrip();
    puts("programmer: 8/16/32/64-bit arithmetic, bases, error recovery and 16000 roundtrips PASS");
    return 0;
}
