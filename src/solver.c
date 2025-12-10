#include "solver.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define MAX_ITERATIONS 100
#define CONVERGENCE_TOL 1e-9
#define MIN_CONDUCTANCE 1e-12

void solver_init(Solver *s, int num_nodes) {
    s->num_nodes = num_nodes;
    s->matrix = (double *)calloc(num_nodes * num_nodes, sizeof(double));
    s->rhs = (double *)calloc(num_nodes, sizeof(double));
    s->solution = (double *)calloc(num_nodes, sizeof(double));
}

void solver_free(Solver *s) {
    free(s->matrix);
    free(s->rhs);
    free(s->solution);
    s->matrix = NULL;
    s->rhs = NULL;
    s->solution = NULL;
}

void solver_clear(Solver *s) {
    memset(s->matrix, 0, s->num_nodes * s->num_nodes * sizeof(double));
    memset(s->rhs, 0, s->num_nodes * sizeof(double));
}

void solver_add_conductance(Solver *s, int node1, int node2, double g) {
    // Ensure minimum conductance for numerical stability
    if (g < MIN_CONDUCTANCE) {
        g = MIN_CONDUCTANCE;
    }
    
    int n = s->num_nodes;
    
    if (node1 >= 0 && node1 < n) {
        s->matrix[node1 * n + node1] += g;
    }
    if (node2 >= 0 && node2 < n) {
        s->matrix[node2 * n + node2] += g;
    }
    if (node1 >= 0 && node1 < n && node2 >= 0 && node2 < n) {
        s->matrix[node1 * n + node2] -= g;
        s->matrix[node2 * n + node1] -= g;
    }
}

void solver_add_current(Solver *s, int node, double current) {
    if (node >= 0 && node < s->num_nodes) {
        s->rhs[node] += current;
    }
}

void solver_set_voltage(Solver *s, int node, double voltage) {
    if (node < 0 || node >= s->num_nodes) return;
    
    int n = s->num_nodes;
    
    // Use large conductance method for voltage source
    double g_large = 1e9;
    s->matrix[node * n + node] += g_large;
    s->rhs[node] += g_large * voltage;
}

int solver_solve(Solver *s) {
    int n = s->num_nodes;
    
    // Create working copies
    double *A = (double *)malloc(n * n * sizeof(double));
    double *b = (double *)malloc(n * sizeof(double));
    
    memcpy(A, s->matrix, n * n * sizeof(double));
    memcpy(b, s->rhs, n * sizeof(double));
    
    // Gaussian elimination with partial pivoting
    for (int k = 0; k < n; k++) {
        // Find pivot
        int max_row = k;
        double max_val = fabs(A[k * n + k]);
        for (int i = k + 1; i < n; i++) {
            if (fabs(A[i * n + k]) > max_val) {
                max_val = fabs(A[i * n + k]);
                max_row = i;
            }
        }
        
        // Check for singular matrix
        if (max_val < 1e-15) {
            free(A);
            free(b);
            return -1;
        }
        
        // Swap rows
        if (max_row != k) {
            for (int j = 0; j < n; j++) {
                double tmp = A[k * n + j];
                A[k * n + j] = A[max_row * n + j];
                A[max_row * n + j] = tmp;
            }
            double tmp = b[k];
            b[k] = b[max_row];
            b[max_row] = tmp;
        }
        
        // Eliminate
        for (int i = k + 1; i < n; i++) {
            double factor = A[i * n + k] / A[k * n + k];
            for (int j = k; j < n; j++) {
                A[i * n + j] -= factor * A[k * n + j];
            }
            b[i] -= factor * b[k];
        }
    }
    
    // Back substitution
    for (int i = n - 1; i >= 0; i--) {
        s->solution[i] = b[i];
        for (int j = i + 1; j < n; j++) {
            s->solution[i] -= A[i * n + j] * s->solution[j];
        }
        s->solution[i] /= A[i * n + i];
        
        // Clamp extreme values for stability
        if (s->solution[i] > 1e6) s->solution[i] = 1e6;
        if (s->solution[i] < -1e6) s->solution[i] = -1e6;
    }
    
    free(A);
    free(b);
    
    return 0;
}

double solver_get_voltage(Solver *s, int node) {
    if (node < 0 || node >= s->num_nodes) {
        return 0.0;
    }
    return s->solution[node];
}
