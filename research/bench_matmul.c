/* cc -std=c17 -O2 research/bench_matmul.c -lm -o /tmp/lint-mm && /tmp/lint-mm */
#include "../src/kernels.h"
#include <stdint.h>
#include <time.h>

static void baseline(const double *a, const double *b, double *out, int rows, int inner, int cols)
{
    for (int i = 0; i < rows; i++)
        for (int j = 0; j < cols; j++)
            out[i*cols+j] = inner_product(a+i*inner, b+j, inner, cols);
}

static void measure(int rows, int inner, int cols, int cancellation)
{
    size_t count = (size_t)rows*cols;
    double *a = malloc((size_t)rows*inner*sizeof *a), *b = malloc((size_t)inner*cols*sizeof *b);
    double *out = malloc(count*sizeof *out);
    int64_t *reference = malloc(count*sizeof *reference);
    if (!a || !b || !out || !reference) exit(EXIT_FAILURE);
    /* Each triplet sums to a small integer. Products and reference partial
       sums fit int64_t; all individual products are exactly representable. */
    static const int64_t terms[] = {INT64_C(10000000000000000), 1, -INT64_C(10000000000000000)};
    for (int i=0; i<rows; i++)
        for (int k=0; k<inner; k++)
            a[i*inner+k] = cancellation ? (double)(terms[k%3]*(1+i%3)) : (double)((31*i+17*k)%101-50)/16;
    for (int k=0; k<inner; k++)
        for (int j=0; j<cols; j++)
            b[k*cols+j] = cancellation ? 1+(k/3+j)%2 : (double)((19*k+37*j)%97-48)/16;

    /* Ordinary inputs have four fractional bits each; accumulate their exact
       integer numerators with eight fractional bits in the product. */
    int scale = cancellation ? 1 : 16;
    for (int i=0; i<rows; i++)
        for (int j=0; j<cols; j++) {
            int64_t sum=0;
            for (int k=0; k<inner; k++)
                sum += (int64_t)(a[i*inner+k]*scale)*(int64_t)(b[k*cols+j]*scale);
            reference[i*cols+j]=sum;
        }
    double column[inner];
    double max_plain_error = 0;
    for (int i=0; i<rows; i++)
        for (int j=0; j<cols; j++) {
            double plain=0;
            for (int k=0; k<inner; k++) plain += a[i*inner+k]*b[k*cols+j];
            max_plain_error=fmax(max_plain_error,fabs(plain-(double)reference[i*cols+j]/(scale*scale)));
        }
    fprintf(stderr,"%dx%dx%d %s plain max abs error %g\n",rows,inner,cols,cancellation?"cancel":"ordinary",max_plain_error);
    for (int round=0; round<6; round++)
        for (int slot=0; slot<2; slot++) {
            int packed=(slot+round)%2;
            clock_t start=clock();
            if (packed) packed_matrix_product(a,b,out,rows,inner,cols,column);
            else baseline(a,b,out,rows,inner,cols);
            double elapsed=(double)(clock()-start)/CLOCKS_PER_SEC;
            for (size_t i=0; i<count; i++)
                if (out[i] != (double)reference[i]/(scale*scale)) numeric_error("reference mismatch");
            printf("%dx%dx%d %s %s %.6f\n",rows,inner,cols,cancellation?"cancel":"ordinary",packed?"packed":"baseline",elapsed);
        }
    free(reference); free(out); free(b); free(a);
}

int main(void)
{
    const int shapes[][3] = {{96,96,96}, {255,255,255}, {384,384,384},
                                {32,384,512}, {64,384,512}, {96,384,512},
                                {64,384,513}, {512,384,32}, {32,96,64}};
    for (size_t i = 0; i < sizeof shapes / sizeof shapes[0]; i++)
        for (int mode = 0; mode <= 1; mode++)
            measure(shapes[i][0], shapes[i][1], shapes[i][2], mode);
    return 0;
}
