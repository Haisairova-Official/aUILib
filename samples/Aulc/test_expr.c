#include "expr.h"
#include <assert.h>
#include <float.h>
#include <locale.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    int count;
    char lines[8][128];
} Trace;

static void record(void *ctx, const char *line) {
    Trace *t = ctx;
    assert(*line && strlen(line) <= 127 && !strchr(line,'\n') && strstr(line," = "));
    if (t->count < 8) strcpy(t->lines[t->count],line);
    ++t->count;
}

static void value(const char *s, int degrees, long double expected) {
    long double result = 0;
    size_t pos = 999;
    int rc = expr_eval(s,degrees,7,&result,&pos,NULL,NULL);
    if (rc || pos || !isfinite(result) ||
        fabsl(result-expected) > 1e-14L*fmaxl(1,fabsl(expected))) {
        fprintf(stderr,"%s => %.20Lg (expected %.20Lg), error %d at %zu\n",
                s,result,expected,rc,pos);
        assert(0);
    }
}

static void error(const char *s, int code, size_t expected) {
    long double result = 123;
    size_t pos = 999;
    int rc = expr_eval(s,1,0,&result,&pos,NULL,NULL);
    if (rc != code || pos != expected || result != 123) {
        fprintf(stderr,"%s => %d at %zu (expected %d at %zu)\n",s,rc,pos,code,expected);
        assert(0);
    }
}

static void steps(void) {
    Trace t = {0};
    long double result;
    assert(!expr_eval("2+3×4^2",0,0,&result,NULL,record,&t));
    assert(result == 50 && t.count == 3);
    assert(!strcmp(t.lines[0],"4 ^ 2 = 16"));
    assert(!strcmp(t.lines[1],"3 × 16 = 48"));
    assert(!strcmp(t.lines[2],"2 + 48 = 50"));
    t.count = 0;
    assert(!expr_eval("log(2,8)+sin(30)÷.5",1,0,&result,NULL,record,&t));
    assert(t.count == 4 && !strcmp(t.lines[0],"log(2, 8) = 3"));
    assert(!strcmp(t.lines[1],"sin(30°) = 0.5"));
    assert(!strcmp(t.lines[2],"0.5 ÷ 0.5 = 1"));
    assert(!strcmp(t.lines[3],"3 + 1 = 4"));
    t.count = 0;
    assert(!expr_eval("2^3^2",0,0,&result,NULL,record,&t));
    assert(t.count == 2 && !strcmp(t.lines[0],"3 ^ 2 = 9"));
    assert(!strcmp(t.lines[1],"2 ^ 9 = 512"));
    t.count = 0;
    assert(!expr_eval("(-2)^2",0,0,&result,NULL,record,&t));
    assert(!strcmp(t.lines[t.count-1],"(-2) ^ 2 = 4"));
    t.count = 0;
    assert(expr_eval("3*4+1/0",0,0,&result,NULL,record,&t) == EXPR_DIV_ZERO);
    assert(t.count == 1 && !strcmp(t.lines[0],"3 × 4 = 12"));
}

static void limits(void) {
    char s[EXPR_MAX_BYTES+2];
    memset(s,'0',EXPR_MAX_BYTES);
    s[EXPR_MAX_BYTES-1] = '7';
    s[EXPR_MAX_BYTES] = 0;
    value(s,0,7);
    s[EXPR_MAX_BYTES] = '0';
    s[EXPR_MAX_BYTES+1] = 0;
    error(s,EXPR_LIMIT,EXPR_MAX_BYTES);
    int n = EXPR_MAX_DEPTH;
    memset(s,'(',n);
    s[n] = '1';
    memset(s+n+1,')',n);
    s[2*n+1] = 0;
    value(s,0,1);
    s[n] = '(';
    error(s,EXPR_LIMIT,(size_t)n+1);
    memset(s,'-',n+1);
    s[n+1] = '1';
    s[n+2] = 0;
    error(s,EXPR_LIMIT,(size_t)n+1);
    for (int i = 0; i <= n; ++i) memcpy(s+2*i,"2^",2);
    strcpy(s+2*n+2,"1");
    error(s,EXPR_LIMIT,2*(size_t)(n+1));
    long double result = 13;
    assert(expr_eval(NULL,0,0,&result,NULL,NULL,NULL) == EXPR_SYNTAX);
    assert(expr_eval("2",0,0,NULL,NULL,NULL,NULL) == EXPR_SYNTAX);
    assert(expr_eval("ans",0,INFINITY,&result,NULL,NULL,NULL) == EXPR_OVERFLOW);
    assert(expr_eval("ans",0,NAN,&result,NULL,NULL,NULL) == EXPR_DOMAIN);
    assert(result == 13);
    assert(!expr_eval("1e-300",0,0,&result,NULL,NULL,NULL) && result == 1e-300L);
}

static unsigned state = 2221;
static unsigned random_word(void) {
    state = state * 1664525u + 1013904223u;
    return state >> 8;
}

static void random_cases(void) {
    char s[128];
    for (int i = 0; i < 5000; ++i) {
        int a = (int)(random_word()%200)-100, b = (int)(random_word()%200)-100;
        int c = (int)(random_word()%99) + 1, d = (int)(random_word()%15);
        snprintf(s,sizeof s,"%d(%d+%d)^2 / %d - %d!",a,b,c,c,d);
        long double fact = 1;
        for (int j = 2; j <= d; ++j) fact *= j;
        value(s,0,(long double)a*(b+c)*(b+c)/c-fact);
    }
    static const char bytes[] = "0123456789e+-*/^!%(),. modtanπ×÷√−\xff\x80";
    for (int i = 0; i < 30000; ++i) {
        size_t n = random_word()%(sizeof s-1), pos = 0;
        for (size_t j = 0; j < n; ++j) s[j] = bytes[random_word()%(sizeof bytes-1)];
        s[n] = 0;
        long double result = 123;
        Trace t = {0};
        int rc = expr_eval(s,i%2,42,&result,&pos,record,&t);
        assert(rc >= 0 && rc <= EXPR_LIMIT && pos <= n);
        assert(rc ? result == 123 : isfinite(result) && fabsl(result) <= DBL_MAX);
    }
}

int main(void) {
    assert(setlocale(LC_NUMERIC,""));
    const long double pi = acosl(-1.L);
    value("2+3*4",0,14);
    value(" 2 × ( 3 + 4 ) ÷ 2 − 5 ",0,2);
    value("2^3^2",0,512);
    value("-2^2",0,-4);
    value("(-2)^2",0,4);
    value("2^-2^2",0,0.0625L);
    value("2^−3",0,0.125L);
    value("-3!+4!",0,18);
    value("3!!",0,720);
    value("0! + 1!",0,2);
    value("170!",0,tgammal(171));
    value("200+10%",0,200.1L);
    value("200×15%",0,30);
    value("(2+3)(4-1)",0,15);
    value("(2) 3+π2",0,6+2*pi);
    value("6/2(1+2)",0,9);
    value("2pi+2e+ans",0,2*pi+2*expl(1)+7);
    value("2sin(30)+cos(60)",1,1.5L);
    value("sin(π/2)+cos(π)+tan(0)",0,0);
    value("sin(180)+cos(-90)+tan(360)",1,0);
    value("asin(.5)+acos(0)+atan(1)",1,165);
    value("asin(1)+acos(-1)+atan(1)",0,1.75L*pi);
    value("ln(e)+log(100)+log(2,8)",0,6);
    value("exp(ln(2))",0,2);
    value("√9+2√(16)+sqrt(4)",0,13);
    value("cbrt(-8)+abs(-3)",0,1);
    value("mod(-7.5,2)+5.5 mod 2",0,0);
    value("1.2mod.1",0,0);
    value(".5E+2 + 1.25e−2 + 3.",0,53.0125L);
    value("0.1+0.2-0.3",0,0);
    value("PI + ANS + SQRT(4)",1,pi+9);
    error("",EXPR_SYNTAX,0);
    error("1 +",EXPR_SYNTAX,3);
    error("1 2",EXPR_SYNTAX,2);
    error("1..5",EXPR_SYNTAX,2);
    error("1,5",EXPR_SYNTAX,1);
    error("1E+",EXPR_SYNTAX,3);
    error("1+",EXPR_SYNTAX,2);
    error("(2+3",EXPR_SYNTAX,4);
    error("sin()",EXPR_SYNTAX,4);
    error("mod(2)",EXPR_SYNTAX,5);
    error("log(2,)",EXPR_SYNTAX,6);
    error("π×@",EXPR_SYNTAX,4);
    error("sin(1,2)",EXPR_SYNTAX,5);
    error("1/(2-2)",EXPR_DIV_ZERO,1);
    error("π÷0",EXPR_DIV_ZERO,2);
    error("5 mod 0",EXPR_DIV_ZERO,2);
    error("0^-1",EXPR_DIV_ZERO,1);
    error("(-2)^.5",EXPR_DOMAIN,4);
    error("(-2)!",EXPR_DOMAIN,4);
    error(".5!",EXPR_DOMAIN,2);
    error("sin(1)+sqrt(-1)",EXPR_DOMAIN,7);
    error("acos(2)",EXPR_DOMAIN,0);
    error("log(1,2)",EXPR_DOMAIN,0);
    error("log(2,-3)",EXPR_DOMAIN,0);
    error("ln(0)",EXPR_DOMAIN,0);
    error("tan(90)",EXPR_DOMAIN,0);
    error("171!",EXPR_OVERFLOW,3);
    error("1e309",EXPR_OVERFLOW,0);
    error("1e-99999",EXPR_OVERFLOW,0);
    error("1e300*1e300",EXPR_OVERFLOW,5);
    error("exp(1000)",EXPR_OVERFLOW,0);
    steps();
    limits();
    random_cases();
    puts("Aulc expression checks passed");
    return 0;
}
