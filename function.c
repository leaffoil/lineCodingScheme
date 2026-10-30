#include "header.h"

#ifdef _WIN32
#include <windows.h>
#endif

#define LINE_W (5 + CHUNK * BIT_W + 1)

#define G_BLANK 0
#define G_H     1
#define G_V     2
#define G_DR    3
#define G_DL    4
#define G_UR    5
#define G_UL    6
#define G_DOT   7
#define G_GUIDE 8

#ifdef ASCII_ONLY
static const char *glyph[] = {" ", "-", "|", "+", "+", "+", "+", ".", ":"};
#define VBAR   "|"
#define AXIS   "+"
#define BOX_TL "+"
#define BOX_TR "+"
#define BOX_BL "+"
#define BOX_BR "+"
#define BOX_H  "="
#define BOX_V  "|"
#define MARK_INV   "*"
#define MARK_NOINV "o"
#else
static const char *glyph[] = {
    " ",
    "\xE2\x94\x80",
    "\xE2\x94\x82",
    "\xE2\x94\x8C",
    "\xE2\x94\x90",
    "\xE2\x94\x94",
    "\xE2\x94\x98",
    "\xC2\xB7",
    ":"
};
#define VBAR   "\xE2\x94\x82"
#define AXIS   "\xE2\x94\x9C"
#define BOX_TL "\xE2\x95\x94"
#define BOX_TR "\xE2\x95\x97"
#define BOX_BL "\xE2\x95\x9A"
#define BOX_BR "\xE2\x95\x9D"
#define BOX_H  "\xE2\x95\x90"
#define BOX_V  "\xE2\x95\x91"
#define MARK_INV   "\xE2\x97\x8F"
#define MARK_NOINV "\xE2\x97\x8B"
#endif

#define C_NONE   0
#define C_SIGNAL 1
#define C_DIM    2
#define C_BIT    3
#define C_LABEL  4
#define C_TITLE  5
#define C_INV    6
#define C_NOINV  7

static const char *color_code[] = {
    "\033[0m",
    "\033[1;36m",
    "\033[90m",
    "\033[1;33m",
    "\033[32m",
    "\033[1;35m",
    "\033[1;31m",
    "\033[1;32m"
};

static int use_color = 0;
static int cur_color = 0;

static void set_color(int c)
{
    if (!use_color || c == cur_color)
        return;
    fputs(color_code[c], stdout);
    cur_color = c;
}

void init_display(void)
{
#ifdef _WIN32
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    SetConsoleOutputCP(65001);
    if (GetConsoleMode(h, &mode) && SetConsoleMode(h, mode | 0x0004))
        use_color = 1;
#else
    use_color = (getenv("NO_COLOR") == NULL);
#endif
}

void wait_for_exit(void)
{
    printf("\nPress Enter to exit...");
    fflush(stdout);
    getchar();
}

int ask_run_again(void)
{
    char line[32];
    const char *p;

    for (;;) {
        printf("\nRun again? [Y/N]: ");
        fflush(stdout);
        if (fgets(line, sizeof line, stdin) == NULL)
            return 0;
        p = line;
        while (*p == ' ' || *p == '\t')
            p++;
        if (*p == 'y' || *p == 'Y')
            return 1;
        if (*p == 'n' || *p == 'N')
            return 0;
        printf("  Please enter Y or N.\n");
    }
}

int read_size(int max_bits)
{
    char line[64];
    char *end;
    long n;

    for (;;) {
        printf("Enter the number of bits (1-%d): ", max_bits);
        fflush(stdout);
        if (fgets(line, sizeof line, stdin) == NULL)
            return -1;
        n = strtol(line, &end, 10);
        while (*end == ' ' || *end == '\t' || *end == '\r' || *end == '\n')
            end++;
        if (end != line && *end == '\0' && n >= 1 && n <= max_bits)
            return (int)n;
        printf("  Invalid size. Please enter a number from 1 to %d.\n", max_bits);
    }
}

int read_bits(int *bits, int len)
{
    char line[4 * MAX_BITS];
    const char *p;
    int n, bad, i;

    for (;;) {
        printf("Enter %d bits (e.g. 1 0 1 1), or press Enter for random: ", len);
        fflush(stdout);
        if (fgets(line, sizeof line, stdin) == NULL)
            return -1;

        n = 0;
        bad = 0;
        for (p = line; *p && !bad; p++) {
            if (*p == '0' || *p == '1') {
                if (n < MAX_BITS)
                    bits[n] = *p - '0';
                n++;
            } else if (*p != ' ' && *p != '\t' && *p != ',' &&
                       *p != '\n' && *p != '\r') {
                printf("  Invalid character '%c' - only 0 and 1 are allowed.\n", *p);
                bad = 1;
            }
        }
        if (bad)
            continue;

        if (n == 0) {
            srand((unsigned)time(NULL));
            for (i = 0; i < len; i++)
                bits[i] = (rand() >> 4) & 1;
            printf("  Random bits: ");
            for (i = 0; i < len; i++)
                printf("%d", bits[i]);
            printf("\n");
            return 0;
        }

        if (n != len) {
            printf("  Expected %d bits but got %d. Try again.\n", len, n);
            continue;
        }
        return 0;
    }
}

static const char *polarity(int level)
{
    return level > 0 ? "pos" : (level < 0 ? "neg" : "zero");
}

static void init_signal(Signal *s, int len, int parts)
{
    memset(s, 0, sizeof *s);
    s->len = len;
    s->parts = parts;
}

void encode_unipolar_nrz(const int *bits, int len, Signal *s)
{
    int i;
    init_signal(s, len, 1);
    for (i = 0; i < len; i++) {
        s->level[i] = bits[i] ? 1 : 0;
        strcpy(s->label[i], bits[i] ? "hi" : "lo");
    }
}

void encode_polar_nrz_l(const int *bits, int len, Signal *s)
{
    int i;
    init_signal(s, len, 1);
    for (i = 0; i < len; i++) {
        s->level[i] = bits[i] ? -1 : 1;
        strcpy(s->label[i], polarity(s->level[i]));
    }
}

void encode_polar_nrz_i(const int *bits, int len, Signal *s, int initial)
{
    int cur = initial;
    int i;
    init_signal(s, len, 1);
    s->has_inv = 1;
    for (i = 0; i < len; i++) {
        s->inv[i] = bits[i] ? 1 : 0;
        if (bits[i])
            cur = -cur;
        s->level[i] = cur;
        sprintf(s->label[i], "%s %s",
                polarity(cur), bits[i] ? "inv" : "no inv");
    }
}

void encode_polar_rz(const int *bits, int len, Signal *s)
{
    int i;
    init_signal(s, len, 2);
    for (i = 0; i < len; i++) {
        s->level[2 * i]     = bits[i] ? 1 : -1;
        s->level[2 * i + 1] = 0;
        strcpy(s->label[i], bits[i] ? "pos RZ" : "neg RZ");
    }
}

void encode_manchester(const int *bits, int len, Signal *s)
{
    int i;
    init_signal(s, len, 2);
    for (i = 0; i < len; i++) {
        s->level[2 * i]     = bits[i] ? -1 :  1;
        s->level[2 * i + 1] = bits[i] ?  1 : -1;
        strcpy(s->label[i], bits[i] ? "nTp" : "pTn");
    }
}

void encode_diff_manchester(const int *bits, int len, Signal *s, int initial)
{
    int cur = initial;
    int i;
    init_signal(s, len, 2);
    s->has_inv = 1;
    for (i = 0; i < len; i++) {
        s->inv[i] = (bits[i] == 0) ? 1 : 0;
        if (bits[i] == 0)
            cur = -cur;
        s->level[2 * i]     = cur;
        s->level[2 * i + 1] = -cur;
        sprintf(s->label[i], "%s %s",
                cur > 0 ? "pTn" : "nTp", bits[i] ? "no inv" : "inv");
        cur = -cur;
    }
}

void encode_bipolar_ami(const int *bits, int len, Signal *s)
{
    int last = -1;
    int i;
    init_signal(s, len, 1);
    for (i = 0; i < len; i++) {
        if (bits[i]) {
            last = -last;
            s->level[i] = last;
        } else {
            s->level[i] = 0;
        }
        strcpy(s->label[i], polarity(s->level[i]));
    }
}

void encode_bipolar_pseudoternary(const int *bits, int len, Signal *s)
{
    int last = -1;
    int i;
    init_signal(s, len, 1);
    for (i = 0; i < len; i++) {
        if (bits[i] == 0) {
            last = -last;
            s->level[i] = last;
        } else {
            s->level[i] = 0;
        }
        strcpy(s->label[i], polarity(s->level[i]));
    }
}

void print_banner(const char *text)
{
    int inner = LINE_W - 2;
    int n = (int)strlen(text);
    int i;

    set_color(C_TITLE);
    fputs(BOX_TL, stdout);
    for (i = 0; i < inner; i++)
        fputs(BOX_H, stdout);
    fputs(BOX_TR, stdout);
    putchar('\n');

    fputs(BOX_V, stdout);
    putchar(' ');
    fputs(text, stdout);
    for (i = 0; i < inner - 1 - n; i++)
        putchar(' ');
    fputs(BOX_V, stdout);
    putchar('\n');

    fputs(BOX_BL, stdout);
    for (i = 0; i < inner; i++)
        fputs(BOX_H, stdout);
    fputs(BOX_BR, stdout);
    set_color(C_NONE);
    putchar('\n');
}

static void put_cells(const unsigned char *cells, int n)
{
    int k;
    for (k = 0; k < n; k++) {
        if (cells[k] == G_BLANK) {
            putchar(' ');
            continue;
        }
        set_color((cells[k] == G_DOT || cells[k] == G_GUIDE) ? C_DIM : C_SIGNAL);
        fputs(glyph[cells[k]], stdout);
    }
    set_color(C_NONE);
}

void print_scheme(int number, int total, const char *title, const char *desc,
                  const int *bits, const Signal *s)
{
    static const char *axis_name[3] = {" +V ", " 0V ", " -V "};
    int p  = s->parts;
    int sw = BIT_W / p;
    int b0, nb, cols;
    int i, k, r, c, n, left;
    int level, row, start, prev_row, lo, hi;
    unsigned char grid[3][CHUNK * BIT_W + 2];
    char text[160];

    sprintf(text, "[%d/%d] %s", number, total, title);
    printf("\n");
    print_banner(text);
    set_color(C_DIM);
    printf(" %s\n", desc);
    if (s->has_inv) {
        set_color(C_INV);
        fputs(" " MARK_INV, stdout);
        set_color(C_DIM);
        fputs(" inversion   ", stdout);
        set_color(C_NOINV);
        fputs(MARK_NOINV, stdout);
        set_color(C_DIM);
        fputs(" no inversion\n", stdout);
    }
    set_color(C_NONE);
    printf("\n");

    for (b0 = 0; b0 < s->len; b0 += CHUNK) {
        nb   = (s->len - b0 < CHUNK) ? s->len - b0 : CHUNK;
        cols = nb * BIT_W;

        for (r = 0; r < 3; r++)
            memset(grid[r], G_BLANK, cols + 1);
        for (c = 0; c < cols; c += 2)
            grid[1][c] = G_DOT;
        for (i = 0; i <= nb; i++)
            for (r = 0; r < 3; r++)
                grid[r][i * BIT_W] = G_GUIDE;

        prev_row = -1;
        for (k = 0; k < nb * p; k++) {
            level = s->level[b0 * p + k];
            row   = 1 - level;
            start = k * sw;

            for (c = start; c < start + sw; c++)
                grid[row][c] = G_H;

            if (k > 0 && prev_row != row) {
                lo = prev_row < row ? prev_row : row;
                hi = prev_row < row ? row : prev_row;
                for (r = lo; r <= hi; r++) {
                    if (r == prev_row)
                        grid[r][start] = (prev_row < row) ? G_DL : G_UL;
                    else if (r == row)
                        grid[r][start] = (prev_row < row) ? G_UR : G_DR;
                    else
                        grid[r][start] = G_V;
                }
            }
            prev_row = row;
        }

        set_color(C_DIM);
        fputs(" Bit ", stdout);
        for (i = 0; i < nb; i++) {
            set_color(C_DIM);
            fputs(VBAR, stdout);
            for (c = 0; c < (BIT_W - 2) / 2; c++)
                putchar(' ');
            set_color(C_BIT);
            putchar('0' + bits[b0 + i]);
            for (c = 0; c < BIT_W - 2 - (BIT_W - 2) / 2; c++)
                putchar(' ');
        }
        set_color(C_DIM);
        fputs(VBAR, stdout);
        set_color(C_NONE);
        putchar('\n');

        if (s->has_inv) {
            set_color(C_DIM);
            fputs(" Inv ", stdout);
            for (i = 0; i < nb; i++) {
                for (c = 0; c < (BIT_W - 2) / 2 + 1; c++)
                    putchar(' ');
                if (s->inv[b0 + i]) {
                    set_color(C_INV);
                    fputs(MARK_INV, stdout);
                } else {
                    set_color(C_NOINV);
                    fputs(MARK_NOINV, stdout);
                }
                for (c = 0; c < BIT_W - 2 - (BIT_W - 2) / 2; c++)
                    putchar(' ');
            }
            set_color(C_NONE);
            putchar('\n');
        }

        set_color(C_DIM);
        fputs(" Sig ", stdout);
        for (i = 0; i < nb; i++) {
            n = (int)strlen(s->label[b0 + i]);
            left = (BIT_W - n) / 2;
            for (c = 0; c < left; c++)
                putchar(' ');
            set_color(C_LABEL);
            fputs(s->label[b0 + i], stdout);
            for (c = 0; c < BIT_W - n - left; c++)
                putchar(' ');
        }
        set_color(C_NONE);
        putchar('\n');

        for (r = 0; r < 3; r++) {
            set_color(C_DIM);
            fputs(axis_name[r], stdout);
            fputs(AXIS, stdout);
            put_cells(grid[r], cols + 1);
            putchar('\n');
        }

        if (b0 + CHUNK < s->len)
            printf("\n");
    }
}
