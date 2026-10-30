#ifndef HEADER_H
#define HEADER_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_BITS   256
#define BIT_W      12
#define CHUNK      6
#define LABEL_LEN  16

typedef struct {
    int  len;
    int  parts;
    int  has_inv;
    int  inv[MAX_BITS];
    int  level[2 * MAX_BITS];
    char label[MAX_BITS][LABEL_LEN];
} Signal;

void init_display(void);
void wait_for_exit(void);
int  ask_run_again(void);
int  read_size(int max_bits);
int  read_bits(int *bits, int len);

void encode_unipolar_nrz(const int *bits, int len, Signal *s);
void encode_polar_nrz_l(const int *bits, int len, Signal *s);
void encode_polar_nrz_i(const int *bits, int len, Signal *s, int initial);
void encode_polar_rz(const int *bits, int len, Signal *s);
void encode_manchester(const int *bits, int len, Signal *s);
void encode_diff_manchester(const int *bits, int len, Signal *s, int initial);
void encode_bipolar_ami(const int *bits, int len, Signal *s);
void encode_bipolar_pseudoternary(const int *bits, int len, Signal *s);

void print_banner(const char *text);
void print_scheme(int number, int total, const char *title, const char *desc,
                  const int *bits, const Signal *s);

#endif
