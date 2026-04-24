/*
 * generate_traces.cpp
 * Generates:
 *   - 4 arrival trace files (lambda = 0.50, 0.55, 0.60, 0.65 cars/min)
 *   - 4 service time trace files:
 *       1. Deterministic (1.5 min fixed)
 *       2. Exponential (mean 1.5 min)
 *       3. Hyper-exponential (50%: mean 1.0, 50%: mean 2.0)
 *       4. Correlated Exponential (mean 1.5, correlation ~0.2)
 *
 * Compile: g++ -O2 -o generate_traces generate_traces.cpp
 * Run:     ./generate_traces
 */

#include <iostream>
#include <fstream>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <string>
#include <vector>
#include <sstream>

// ─── RNG Utilities ────────────────────────────────────────────────────────────

// Linear Congruential Generator (portable, seedable)
static unsigned long rng_state = 123456789UL;

void rng_seed(unsigned long seed) { rng_state = seed; }

double rng_uniform() {
    rng_state = rng_state * 1664525UL + 1013904223UL;
    return (double)(rng_state & 0x7FFFFFFFUL) / (double)0x7FFFFFFFUL;
}

// Exponential variate via inverse transform
double rng_exponential(double mean) {
    double u = rng_uniform();
    while (u == 0.0) u = rng_uniform();
    return -mean * log(u);
}

// ─── Correlated Exponential (using lag-1 AR model on uniform) ─────────────────
// Uses the method: U_n = rho*U_{n-1} + (1-rho)*V_n  where V_n ~ U(0,1)
// Then X_n = -mean * ln(U_n)  gives exponential with lag-1 correlation ~ rho
double rng_correlated_exponential(double mean, double rho, double &prev_u) {
    double v = rng_uniform();
    double u = rho * prev_u + (1.0 - rho) * v;
    // clamp to avoid log(0)
    if (u <= 0.0) u = 1e-10;
    if (u >= 1.0) u = 1.0 - 1e-10;
    prev_u = u;
    return -mean * log(u);
}

// ─── File Writers ─────────────────────────────────────────────────────────────

void write_arrival_trace(const std::string &filename, double lambda, int n_cars) {
    std::ofstream f(filename.c_str());
    if (!f.is_open()) {
        std::cerr << "ERROR: Cannot open " << filename << "\n";
        return;
    }
    f << "# Arrival inter-arrival times (minutes) for lambda=" << lambda << "\n";
    f << "# n_cars=" << n_cars << "\n";
    double mean_iat = 1.0 / lambda;
    for (int i = 0; i < n_cars; ++i) {
        double iat = rng_exponential(mean_iat);
        f << iat << "\n";
    }
    f.close();
    std::cout << "  Written: " << filename << "\n";
}

void write_deterministic_trace(const std::string &filename, int n_cars) {
    std::ofstream f(filename.c_str());
    f << "# Deterministic service times (minutes), fixed=1.5\n";
    f << "# n_cars=" << n_cars << "\n";
    for (int i = 0; i < n_cars; ++i)
        f << "1.5\n";
    f.close();
    std::cout << "  Written: " << filename << "\n";
}

void write_exponential_trace(const std::string &filename, int n_cars) {
    std::ofstream f(filename.c_str());
    f << "# Exponential service times (minutes), mean=1.5\n";
    f << "# n_cars=" << n_cars << "\n";
    for (int i = 0; i < n_cars; ++i)
        f << rng_exponential(1.5) << "\n";
    f.close();
    std::cout << "  Written: " << filename << "\n";
}

void write_hyperexponential_trace(const std::string &filename, int n_cars) {
    std::ofstream f(filename.c_str());
    f << "# Hyper-exponential service times (minutes): 50% mean=1.0, 50% mean=2.0\n";
    f << "# n_cars=" << n_cars << "\n";
    for (int i = 0; i < n_cars; ++i) {
        double s;
        if (rng_uniform() < 0.5)
            s = rng_exponential(1.0);
        else
            s = rng_exponential(2.0);
        f << s << "\n";
    }
    f.close();
    std::cout << "  Written: " << filename << "\n";
}

void write_correlated_exponential_trace(const std::string &filename, int n_cars) {
    std::ofstream f(filename.c_str());
    f << "# Correlated exponential service times (minutes), mean=1.5, rho~0.2\n";
    f << "# n_cars=" << n_cars << "\n";
    double rho = 0.2;
    double prev_u = rng_uniform();
    if (prev_u <= 0.0) prev_u = 1e-10;
    for (int i = 0; i < n_cars; ++i)
        f << rng_correlated_exponential(1.5, rho, prev_u) << "\n";
    f.close();
    std::cout << "  Written: " << filename << "\n";
}

// ─── Main ─────────────────────────────────────────────────────────────────────
int main() {
    const int N_CARS = 10000;
    const double lambdas[] = {0.50, 0.55, 0.60, 0.65};
    const int N_LAMBDA = 4;

    std::cout << "=== Lake Mburo Simulation: Trace File Generator ===\n\n";

    // Arrival traces
    std::cout << "[1] Generating arrival trace files...\n";
    for (int i = 0; i < N_LAMBDA; ++i) {
        rng_seed(42UL + (unsigned long)(i * 997));
        std::ostringstream fname;
        fname << "../traces/arrivals_lambda_";
        // e.g. 0.50 -> "050"
        int lam_int = (int)(lambdas[i] * 100 + 0.5);
        if (lam_int < 100) fname << "0";
        fname << lam_int << ".txt";
        write_arrival_trace(fname.str(), lambdas[i], N_CARS);
    }

    // Service time traces
    std::cout << "\n[2] Generating service time trace files...\n";

    rng_seed(7777UL);
    write_deterministic_trace("../traces/service_deterministic.txt", N_CARS);

    rng_seed(8888UL);
    write_exponential_trace("../traces/service_exponential.txt", N_CARS);

    rng_seed(9999UL);
    write_hyperexponential_trace("../traces/service_hyperexponential.txt", N_CARS);

    rng_seed(1111UL);
    write_correlated_exponential_trace("../traces/service_correlated_exp.txt", N_CARS);

    std::cout << "\n[DONE] All 8 trace files written to ../traces/\n";
    return 0;
}