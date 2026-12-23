/* Application-side editor. The parser has no knowledge of windows, key codes
 * or history. Editable expressions use ASCII so byte and cursor offsets agree. */
#ifndef AULC_FORMULA_H
#define AULC_FORMULA_H
#include "expr.h"
#include <stdio.h>
#include <string.h>

enum { ROWS = 7, SAVED = 12 };
typedef struct {
    char input[513];
    long double previous;
    int radians;
    Bindings fixed;
} Expression;
typedef struct {
    Expression edit, log[SAVED], draft;
    int count, recall, caret, done, error, steps, first, lines, overflow, equation;
    long double result, ans, vars[3];
    char output[80], row[ROWS][128];
} Formula;

static const char *issue(int code) {
    static const char *const errors[] = {"",           "检查算式",        "不能除以零",
                                         "超出定义域", "数值溢出",        "算式太长或嵌套过深",
                                         "无实数解",   "无穷多解",        "不支持此类方程或嵌套",
                                         "未找到实根", "请使用 X、Y 或 Z"};
    return errors[code];
}

static void record_step(void *context, const char *line) {
    Formula *f = context;
    int index = f->lines++ - f->first;
    if (index >= 0 && index < ROWS)
        snprintf(f->row[index], sizeof f->row[index], "%s", line);
}

static void preview(Formula *f, int submit) {
    size_t at = 0;
    f->lines = 0;
    const char *s = f->edit.input;
    f->equation = strpbrk(s, "=;") != NULL;
    if (f->equation && !submit) {
        f->error = 0;
        strcpy(f->output, "SOLVE");
        return;
    }
    if (f->equation) {
        f->error = expr_solve(s, !f->edit.radians, f->edit.previous, &f->result, &at, f->vars,
                              f->output, &f->edit.fixed);
        if (f->error == EQ_MANY)
            return;
    } else
        f->error = *s ? expr_calculate(s, !f->edit.radians, f->edit.previous, &f->result, &at,
                                       record_step, f, f->vars, NULL)
                      : 0;
    if (!*s) {
        f->result = 0;
        strcpy(f->output, "0");
    } else if (f->error) {
        f->lines = 0;
        if (!submit && f->error == 1)
            strcpy(f->output, "…");
        else {
#ifdef __ANDROID__
            /* The native editor places the caret at the failing token. A
             * byte offset into an internal template would mislead the user. */
            strcpy(f->output, issue(f->error));
#else
            snprintf(f->output, sizeof f->output, "%s · 第 %zu 位", issue(f->error), at + 1);
#endif
            if (submit && f->error < EQ_NONE)
                f->caret = (int)at;
        }
    } else {
        if (!f->equation)
            snprintf(f->output, sizeof f->output, strstr(s, "d(") ? "%.10Lg" : "%.15Lg",
                     f->result == 0 ? 0.L : f->result);
        if (submit && !f->done) {
            f->done = 1;
            f->ans = f->result;
            f->recall = 0;
            f->caret = (int)strlen(s);
            memmove(f->log + 1, f->log, sizeof f->log - sizeof *f->log);
            f->log[0] = f->edit;
            if (f->count < SAVED)
                f->count++;
        }
    }
}

static void formula_page(Formula *f, int offset) {
    int next = f->first + offset;
    if (next >= 0 && next < f->lines) {
        f->first = next;
        preview(f, 0);
    }
}

static void formula_action(Formula *f, int key, const char *token, int wide) {
    char *s = f->edit.input;
    int n = (int)strlen(s);
    f->overflow = 0;
    if (key == '=') {
        f->first = 0;
        preview(f, 1);
        f->steps = wide && f->lines > 1;
        return;
    }
    if (key == 0xff52 || key == 0xff54) {
        int index = f->recall + (key == 0xff52 ? 1 : -1);
        if (index < 0 || index > f->count)
            return;
        if (!f->recall)
            f->draft = f->edit;
        f->recall = index;
        f->edit = index ? f->log[index - 1] : f->draft;
        f->caret = (int)strlen(s);
    } else if (key == 0xff51 || key == 0xff53 || key == 0xff50 || key == 0xff57) {
        if (key == 0xff51 && f->caret)
            --f->caret;
        if (key == 0xff53 && f->caret < n)
            ++f->caret;
        if (key == 0xff50)
            f->caret = 0;
        if (key == 0xff57)
            f->caret = n;
    } else {
        f->recall = 0;
        if (key == 'C') {
            f->edit.fixed.mask = 0;
            *s = 0;
            f->caret = 0;
            f->edit.previous = f->ans;
        } else if (key == 'B' || key == 0xffff) {
            if (key == 'B' && f->caret)
                --f->caret;
            else if (key == 'B' || f->caret == n)
                return;
            memmove(s + f->caret, s + f->caret + 1, (size_t)(n - f->caret));
            if (!*s)
                f->edit.previous = f->ans;
        } else if (key == 'R') {
            f->edit.radians ^= 1;
        } else if (token && *token) {
            if (f->done) {
                strcpy(s, strchr("+-*/^!%", *token) || !strcmp(token, " mod ") ? "ans" : "");
                f->edit.previous = f->ans;
                n = f->caret = (int)strlen(s);
            }
            int length = (int)strlen(token);
            if (n + length >= (int)sizeof f->edit.input) {
                f->overflow = 1;
                return;
            }
            memmove(s + f->caret + length, s + f->caret, (size_t)(n - f->caret + 1));
            memcpy(s + f->caret, token, (size_t)length);
            f->caret += length;
        } else
            return;
    }
    f->done = f->steps = f->first = 0;
    preview(f, 0);
}

#ifndef __ANDROID__
static void print_step(void *context, const char *line) {
    printf("%d. %s\n", ++*(int *)context, line);
}

static int solve(const char *input, int degrees) {
    long double answer;
    size_t at;
    int count = 0;
    int error = expr_eval(input, degrees, 0, &answer, &at, NULL, NULL);
    if (error) {
        fprintf(stderr, "%s · byte %zu\n", issue(error), at + 1);
        return 1;
    }
    expr_eval(input, degrees, 0, &answer, &at, print_step, &count);
    printf("= %.15Lg\n", answer == 0 ? 0.L : answer);
    return 0;
}
#endif
#endif
