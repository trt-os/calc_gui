// calc_gui: a calculator window made with trtos_trtui. Needs trtos_wm (run alone it exits 1).
// Buttons or keys: 0-9 . + - * / = (Enter too), C clears, < (Backspace) deletes the last typed character. It works like a
// pocket calculator: each operator applies the one before it, so 2+3*4 is 20. A minus where a number would start begins a negative
// number (5*-3). Numbers are doubles; results show up to 8 decimals with trailing zeros dropped, and past 1e15 or dividing by zero
// shows ERROR until C.
#include "trtos_trtui.h"
#include "trtos_wm.h"

static trtos_trtui_widget *display;
static double acc;                 // the result so far (left operand)
static char op;                    // operator waiting for its right operand, or 0
static char entry[20];             // the number being typed
static int elen, has_entry, just_eval, err;   // just_eval: '=' was the last key, so a digit starts afresh

static void put(char *dst, const char *src) { while ((*dst++ = *src++)); }

static double parse(void) {
    double v = 0, place = 1;
    int i = entry[0] == '-', neg = i, frac = 0;
    for (; i < elen; i++) {
        if (entry[i] == '.') frac = 1;
        else if (!frac) v = v * 10 + (entry[i] - '0');
        else { place /= 10; v += (entry[i] - '0') * place; }
    }
    return neg ? -v : v;
}
static void fmt(double v, char *out) {
    if (v != v || v > 1e15 || v < -1e15) { put(out, "ERROR"); return; }
    int neg = v < 0;
    if (neg) v = -v;
    unsigned long long ip = (unsigned long long)v, fp = (unsigned long long)((v - (double)ip) * 1e8 + 0.5);
    if (fp >= 100000000ULL) { ip++; fp -= 100000000ULL; }
    char tmp[24];
    int n = 0, k = 0;
    if (neg && (ip || fp)) out[n++] = '-';
    do { tmp[k++] = '0' + ip % 10; ip /= 10; } while (ip);
    while (k) out[n++] = tmp[--k];
    if (fp) {
        out[n++] = '.';
        int digits = 8;
        while (fp % 10 == 0) { fp /= 10; digits--; }           // drop trailing zeros
        for (int d = 0; d < digits; d++) { tmp[d] = '0' + fp % 10; fp /= 10; }
        while (digits) out[n++] = tmp[--digits];
    }
    out[n] = 0;
}
static double apply(double a, char o, double b) {
    if (o == '+') return a + b;
    if (o == '-') return a - b;
    if (o == '*') return a * b;
    if (b == 0) { err = 1; return 0; }
    return a / b;
}
static void show(void) {
    char s[TRTOS_TRTUI_TEXT];
    if (err) put(s, "ERROR");
    else if (has_entry) { for (int i = 0; i < elen; i++) s[i] = entry[i]; s[elen] = 0; if (!elen) put(s, "0"); }
    else fmt(acc, s);
    trtos_trtui_set_text(display, s);
}
static void key(int c) {
    if (c == 'c' || c == 'C') { acc = 0; op = 0; elen = has_entry = just_eval = err = 0; show(); return; }
    if (err) return;
    if ((c >= '0' && c <= '9') || c == '.') {
        if (just_eval) { acc = 0; op = 0; just_eval = 0; }
        if (!has_entry) { elen = 0; has_entry = 1; }
        if (c == '.') {
            for (int i = 0; i < elen; i++) if (entry[i] == '.') { show(); return; }
            if (elen == 0 || (elen == 1 && entry[0] == '-')) entry[elen++] = '0';
        } else if (elen == 1 && entry[0] == '0') elen = 0;     // no leading zeros
        if (elen < 15) entry[elen++] = c;
    } else if (c == '<' || c == 8 || c == 127) {
        if (has_entry && elen) elen--;
    } else if (c == '-' && !has_entry && (op || (!just_eval && acc == 0))) {   // a minus where a number starts: negative
        has_entry = 1;
        elen = 0;
        entry[elen++] = '-';
    } else if (c == '+' || c == '-' || c == '*' || c == '/' || c == '=') {
        if (has_entry) { double v = parse(); acc = op ? apply(acc, op, v) : v; }   // (no number typed: just change the operator)
        has_entry = 0;
        if (c == '=') { op = 0; just_eval = 1; } else { op = c; just_eval = 0; }
    }
    show();
}

static void on_button(trtos_trtui_widget *button, void *user) { key(*(const char *)user); }
static int on_event(uint32_t type, uint32_t a, uint32_t b, uint32_t c) {   // the keyboard
    if (type != TRTOS_WM_EV_KEY || !(c & TRTOS_WM_PRESSED)) return 0;
    int k = a == 10 || a == 13 ? '=' : (int)a;
    for (const char *p = "0123456789.+-*/=cC<"; *p; p++) if (*p == k) { key(k); return 1; }
    if (k == 8 || k == 127) { key('<'); return 1; }
    return 0;
}

__attribute__((export_name("trtos_start")))
void trtos_start(void) {
    static const char rows[5][5] = {"C<", "789/", "456*", "123-", "0.=+"};
    if (trtos_trtui_open() < 0) SYS(exit, 1, 0, 0);
    trtos_trtui_widget *root = trtos_trtui_root();
    trtos_trtui_set_layout(root, 0, TRTOS_TRTUI_CENTER, 1);   // display and rows as wide as the window
    display = trtos_trtui_label(root, "0", 1);
    for (int r = 0; r < 5; r++) {
        trtos_trtui_widget *row = trtos_trtui_box(root, 1);
        for (int i = 0; rows[r][i]; i++) {
            char text[4] = {' ', rows[r][i], ' ', 0};         // spaces make the buttons wider
            trtos_trtui_button(row, text, on_button, (void *)&rows[r][i]);
        }
    }
    trtos_trtui_set_event_hook(on_event);
    SYS(exit, trtos_trtui_run(), 0, 0);
}
