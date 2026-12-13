#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <mpi.h>


double f(double x)
{
    return 4.0 / (1.0 + x * x);
}


double trapezoid(long long first, long long last, double dx)
{
    if (last <= first) return 0.0;
    double sum = (f(first * dx) + f(last * dx)) / 2.0;
    for (long long k = first + 1; k < last; k++)
        sum += f(k * dx);
    return sum * dx;
}

int main(int argc, char *argv[])
{
    int myrank, size;
    MPI_Status Status;

    MPI_Init(&argc, &argv);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    MPI_Comm_rank(MPI_COMM_WORLD, &myrank);

    long long N = 1000;
    if (argc > 1) N = atoll(argv[1]);
    double dx = 1.0 / N;
    double I0 = 0.0, T1 = 0.0;
    long long range[2];
    double Ii;


    if (myrank == 0) {
        double t = MPI_Wtime();
        I0 = trapezoid(0, N, dx);
        T1 = MPI_Wtime() - t;
    }

    MPI_Barrier(MPI_COMM_WORLD);
    double begin = MPI_Wtime();

    if (myrank == 0) {
        long long base = N / size;
        long long rem  = N % size;
        long long first = 0;
        for (int i = 0; i < size; i++) {
            long long count;
	    if (i < rem)
    		count = base + 1;
	    else
                count = base;
            long long part[2] = { first, first + count };
            if (i == 0) {
                range[0] = part[0];
                range[1] = part[1];
            } else {
                MPI_Send(part, 2, MPI_LONG_LONG, i, i, MPI_COMM_WORLD);
            }
            first += count;
        }
    } else {

        MPI_Recv(range, 2, MPI_LONG_LONG, 0, myrank, MPI_COMM_WORLD, &Status);
    }


    Ii = trapezoid(range[0], range[1], dx);


    if (myrank != 0) {
        MPI_Send(&Ii, 1, MPI_DOUBLE, 0, 100 + myrank, MPI_COMM_WORLD);
    } else {
        double *parts = malloc(size * sizeof(double));
        parts[0] = Ii;
        double I = Ii;
        for (int i = 1; i < size; i++) {
            MPI_Recv(&parts[i], 1, MPI_DOUBLE, i, 100 + i, MPI_COMM_WORLD, &Status);
            I += parts[i];
        }
        double Tp = MPI_Wtime() - begin;


    printf("N = %lld, p = %d\n", N, size);

	for (int i = 0; i < size; i++) {
    	    printf("rank %d: I_%d = %.15f\n", i, i, parts[i]);
    	}

    printf("I  = %.15f\n", I);
    printf("I0 = %.15f\n", I0);
    printf("|I - I0| = %.3e\n", fabs(I - I0));

    printf("T1 = %.6e s, Tp = %.6e s, speedup S = %.3f\n",
       T1, Tp, T1 / Tp);

    free(parts);
    }
    MPI_Finalize();
    return 0;
}
