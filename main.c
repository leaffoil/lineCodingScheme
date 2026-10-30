#include "header.h"

int main(void)
{
    int bits[MAX_BITS];
    static Signal sig;
    int total = 10;
    int size;
    int i;

    init_display();

    do {
        print_banner("LINE CODING DEMONSTRATION");
        printf("\n");

        size = read_size(MAX_BITS);
        if (size < 0 || read_bits(bits, size) != 0) {
            wait_for_exit();
            return 1;
        }

        printf("\nInput (%d bits): ", size);
        for (i = 0; i < size; i++)
            printf("%d", bits[i]);
        printf("\n");

        encode_unipolar_nrz(bits, size, &sig);
        print_scheme(1, total, "Unipolar NRZ",
                     "1 = high (+V)   0 = low (0V)", bits, &sig);

        encode_polar_nrz_l(bits, size, &sig);
        print_scheme(2, total, "Polar NRZ-L",
                     "1 = negative   0 = positive", bits, &sig);

        encode_polar_nrz_i(bits, size, &sig, 1);
        print_scheme(3, total, "Polar NRZ-I (initially hi)",
                     "1 = inversion   0 = no inversion", bits, &sig);

        encode_polar_nrz_i(bits, size, &sig, -1);
        print_scheme(4, total, "Polar NRZ-I (initially lo)",
                     "1 = inversion   0 = no inversion", bits, &sig);

        encode_polar_rz(bits, size, &sig);
        print_scheme(5, total, "Polar RZ",
                     "1 = pos, back to zero mid-bit   0 = neg, back to zero mid-bit",
                     bits, &sig);

        encode_manchester(bits, size, &sig);
        print_scheme(6, total, "Polar Biphase Manchester",
                     "1 = negative to positive (nTp)   0 = positive to negative (pTn)",
                     bits, &sig);

        encode_diff_manchester(bits, size, &sig, 1);
        print_scheme(7, total, "Polar Biphase Differential Manchester (initially hi)",
                     "1 = no inversion   0 = inversion   (always a mid-bit transition)",
                     bits, &sig);

        encode_diff_manchester(bits, size, &sig, -1);
        print_scheme(8, total, "Polar Biphase Differential Manchester (initially lo)",
                     "1 = no inversion   0 = inversion   (always a mid-bit transition)",
                     bits, &sig);

        encode_bipolar_ami(bits, size, &sig);
        print_scheme(9, total, "Bipolar AMI",
                     "0 = zero   1 = alternating +V / -V", bits, &sig);

        encode_bipolar_pseudoternary(bits, size, &sig);
        print_scheme(10, total, "Bipolar Pseudoternary",
                     "1 = zero   0 = alternating +V / -V", bits, &sig);

        printf("\n");
    } while (ask_run_again());

    return 0;
}
