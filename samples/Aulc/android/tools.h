/* Stateful tools share the editor, angle unit and variable memory. The
 * plot and function table also share their centre and sample interval. */
#ifndef AULC_TOOLS_H
#define AULC_TOOLS_H
static const char modes[][16] = {"科学计算", "方程 / 联立", "统计", "函数表", "函数图形", "程序员"};
static int function_mode(Model *m) {
    return m->mode == TABLE || m->mode == GRAPH;
}

#include "curves.h"
static void statistics(Model *m, double *v) {
    double sorted[128], sum = 0, squares = 0, mean = 0, dev = 0;
    int n = m->n;
    for (int i = 0; i < n; i++) {
        double x = m->data[i], d = x - mean;
        mean += d / (i + 1);
        dev += d * (x - mean);
        sum += x;
        squares += x * x;
        int j = i;
        while (j && sorted[j - 1] > x) {
            sorted[j] = sorted[j - 1];
            j--;
        }
        sorted[j] = x;
    }
    if (n) {
        v[0] = n;
        v[1] = mean;
        v[2] = sum;
        v[3] = squares;
        v[4] = sqrt(dev / n);
        v[5] = n == 1 ? NAN : sqrt(dev / (n - 1));
        v[6] = dev / n;
        v[7] = n == 1 ? NAN : dev / (n - 1);
        v[8] = sorted[0];
        v[9] = sorted[n - 1];
        v[10] = sorted[n / 2] / 2 + sorted[(n - 1) / 2] / 2;
        v[11] = m->data[n - 1];
    }
}
static void tool_key(Model *m, int i) {
    Formula *f = &m->f;
    if (i == MODE) {
        m->menu ^= 1;
        f->steps = m->shift = 0;
        return;
    }
    if (i >= CALC && i <= BASE) {
        m->menu = m->shift = f->steps = m->graph_error = 0;
        m->prog = i == BASE;
        m->mode = i;
        m->panel = 0;
        if (function_mode(m))
            f->edit.fixed.mask = 0;
        if (i == STAT)
            edit_key(m, AC);
        else if (function_mode(m)) {
            f->done = 0;
            preview(f, 0);
        }
        return;
    }
    if (i == AUX5) {
        m->panel = 0;
        return;
    }
    if (m->mode == STAT) {
        if (i == AUX0 || i == EQ_SIGN) {
            if (m->n)
                m->n--;
        } else if (i == AUX1)
            m->n = 0;
        else if (i == SOLVE || i == STEPS)
            m->panel = 1;
        else if (*f->edit.input && !f->equation) {
            if (m->n == 128) {
                m->panel = 1;
                return;
            }
            edit_key(m, EQUAL);
            if (f->done && !f->error) {
                m->data[m->n++] = (double)f->result;
                edit_key(m, AC);
            }
        }
        return;
    }
    if (i == EQ_SIGN || i == NEW_LINE) {
        if (!m->shift) {
            edit_key(m, i);
            return;
        }
        m->shift = 0;
    }
    if (i == AUX4 || i == NEW_LINE)
        m->mode = m->mode == GRAPH ? TABLE : GRAPH;
    else if (i == AUX0 || i == AUX1)
        m->cursor += i == AUX0 ? -1 : 1;
    else if (i == AUX2 || i == AUX3) {
        int z = i == AUX2 ? 1 : -1;
        if (abs(m->zoom + z) <= 20) {
            m->zoom += z;
            m->vertical = max(-1000000, min(1000000, (int)round(m->vertical * (z == 1 ? .5 : 2))));
            m->cursor = (int)round(m->cursor * (z == 1 ? .5 : 2));
        }
    } else if (i == EQ_SIGN)
        m->cursor = m->vertical = m->zoom = 0;
    else if (i == AUX6 || i == AUX7)
        m->vertical = max(-1000000, min(1000000, m->vertical + (i == AUX6 ? 1 : -1)));
    else {
        if (!*f->edit.input)
            return;
        Curves g;
        int err = check_curves(&g, f);
        if (err) {
            m->graph_error = 1;
            f->error = err;
            if (err == EXPR_LIMIT)
                strcpy(f->output, "超出绘图范围或含积分、求和");
            else
                snprintf(f->output, sizeof f->output, "请检查第 %d 行", g.n);
            return;
        }
        f->error = f->done = f->overflow = m->graph_error = 0;
        m->panel = 1;
    }
    m->cursor = max(-1000000, min(1000000, m->cursor));
}
#endif
