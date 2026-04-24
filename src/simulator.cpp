/*
 * simulator.cpp
 * Models a single-server queue (park entry booth) using pre-generated
 * trace files for both inter-arrival times and service times.
 *
 * Compile:  g++ -O2 -o simulator simulator.cpp -lm
 *
 * Usage:
 *   ./simulator <arrival_trace> <service_trace> [--verbose]
 *
 * Example:
 *   ./simulator ../traces/arrivals_lambda_050.txt ../traces/service_exponential.txt
 *
 * Output:
 *   Mean queueing delay (Wq), Std Dev of queueing delay, and key stats
 *   printed to stdout.  A CSV summary line is also appended to results.csv.
 *
 * ─── System Model ──────────────────────────────────────────────────────────────
 *
 *   Arrivals ──► [Queue] ──► [Server/Booth] ──► Departure
 *
 *   State Variables:
 *     - clock          : simulation clock (minutes)
 *     - server_busy    : boolean (0=idle, 1=busy)
 *     - server_free_at : time when server becomes free
 *     - n_in_queue     : number of cars currently waiting
 *     - queue[]        : array of arrival times (for queueing delay calc)
 *
 *   Events:
 *     1. ARRIVAL  — a car enters the system
 *     2. DEPARTURE — the car at the head of queue finishes service
 *
 *   Trace-Driven Logic:
 *     Inter-arrival times and service times are read sequentially from files.
 *     No formula-based generation is done during the simulation itself.
 */

#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <cmath>
#include <cassert>
#include <iomanip>
#include <algorithm>
#include <numeric>

// ─── Data Structures ──────────────────────────────────────────────────────────

struct SimStats {
    int    n_cars;
    double mean_qdelay;    // mean queueing delay (Wq)
    double stddev_qdelay;  // std dev of queueing delay
    double mean_stime;     // mean service time
    double mean_wtime;     // mean total wait (Wq + service)
    double utilization;    // server utilization (rho)
    double mean_queue_len; // time-average queue length (Lq)
};

// ─── File Loader ──────────────────────────────────────────────────────────────

bool load_trace(const std::string &filename, std::vector<double> &data) {
    std::ifstream f(filename.c_str());
    if (!f.is_open()) {
        std::cerr << "ERROR: Cannot open trace file: " << filename << "\n";
        return false;
    }
    std::string line;
    while (std::getline(f, line)) {
        if (line.empty() || line[0] == '#') continue;  // skip comments
        std::istringstream ss(line);
        double val;
        if (ss >> val) data.push_back(val);
    }
    f.close();
    return true;
}

// ─── Statistics Helpers ───────────────────────────────────────────────────────

double compute_mean(const std::vector<double> &v) {
    if (v.empty()) return 0.0;
    double sum = 0.0;
    for (size_t i = 0; i < v.size(); ++i) sum += v[i];
    return sum / (double)v.size();
}

double compute_stddev(const std::vector<double> &v, double mean) {
    if (v.size() < 2) return 0.0;
    double var = 0.0;
    for (size_t i = 0; i < v.size(); ++i) {
        double d = v[i] - mean;
        var += d * d;
    }
    // sample std dev
    return sqrt(var / (double)(v.size() - 1));
}

// ─── Core Simulator ───────────────────────────────────────────────────────────

SimStats run_simulation(const std::vector<double> &inter_arrivals,
                        const std::vector<double> &service_times,
                        bool verbose) {

    int n = (int)std::min(inter_arrivals.size(), service_times.size());

    // ── State Variables ──
    double clock          = 0.0;   // simulation clock (minutes)
    double server_free_at = 0.0;   // when server becomes available
    bool   server_busy    = false;

    // Per-car measurements
    std::vector<double> queueing_delays;   // time waiting in queue only
    std::vector<double> sojourn_times;     // total time in system
    queueing_delays.reserve(n);
    sojourn_times.reserve(n);

    // For time-average queue length (Lq)
    double area_queue     = 0.0;   // integral of queue length over time
    double last_event_time = 0.0;
    int    n_in_queue      = 0;    // current cars waiting (not being served)

    // For server utilization
    double total_service_time = 0.0;

    if (verbose) {
        std::cout << std::fixed << std::setprecision(4);
        std::cout << "\n--- Verbose Event Log (first 20 cars) ---\n";
        std::cout << std::setw(6) << "Car"
                  << std::setw(10) << "Arrive"
                  << std::setw(10) << "SvcStart"
                  << std::setw(10) << "Depart"
                  << std::setw(10) << "Wq"
                  << std::setw(10) << "SvcTime"
                  << "\n";
        std::cout << std::string(56, '-') << "\n";
    }

    // ── Main Simulation Loop ──
    double arrival_time = 0.0;

    for (int car = 0; car < n; ++car) {
        // Compute this car's arrival time
        arrival_time += inter_arrivals[car];
        double svc_time = service_times[car];
        if (svc_time <= 0.0) svc_time = 1e-6;  // guard against zero service

        // Update area under queue length curve up to this arrival
        double dt = arrival_time - last_event_time;
        area_queue += n_in_queue * dt;
        last_event_time = arrival_time;

        // Determine when service starts
        double svc_start;
        double queueing_delay;

        if (!server_busy || server_free_at <= arrival_time) {
            // Server is free — car goes straight to service
            svc_start      = arrival_time;
            queueing_delay = 0.0;
            server_busy    = true;
        } else {
            // Car must wait in queue
            svc_start      = server_free_at;
            queueing_delay = svc_start - arrival_time;
            n_in_queue++;
        }

        double depart_time = svc_start + svc_time;

        // Update area for the time in queue while this car was waiting
        // (we do this step-by-step in a simplified single-pass fashion)
        if (queueing_delay > 0.0) {
            // When this car's service starts, one fewer in queue
            // (approximation in single-pass: account at next event)
            // We handle this by decrementing n_in_queue when service starts
        }

        // Update server state
        server_free_at = depart_time;

        // When this car's service starts, queue length decreases
        if (queueing_delay > 0.0) {
            // Area contribution of this car waiting
            area_queue += 1.0 * queueing_delay;  // add 1 car * queueing_delay
            n_in_queue--;                          // car moves to service
        }

        total_service_time += svc_time;

        queueing_delays.push_back(queueing_delay);
        sojourn_times.push_back(queueing_delay + svc_time);

        if (verbose && car < 20) {
            std::cout << std::setw(6) << (car + 1)
                      << std::setw(10) << arrival_time
                      << std::setw(10) << svc_start
                      << std::setw(10) << depart_time
                      << std::setw(10) << queueing_delay
                      << std::setw(10) << svc_time
                      << "\n";
        }
    }

    // ── Compute Statistics ──
    double sim_duration = last_event_time > 0.0 ? last_event_time : 1.0;

    SimStats st;
    st.n_cars        = n;
    st.mean_qdelay   = compute_mean(queueing_delays);
    st.stddev_qdelay = compute_stddev(queueing_delays, st.mean_qdelay);
    st.mean_stime    = total_service_time / n;
    st.mean_wtime    = compute_mean(sojourn_times);
    st.utilization   = total_service_time / sim_duration;
    st.mean_queue_len = area_queue / sim_duration;

    return st;
}

// ─── Result Printer ───────────────────────────────────────────────────────────

void print_results(const SimStats &st,
                   const std::string &arrival_file,
                   const std::string &service_file) {
    std::cout << "\n";
    std::cout << "╔══════════════════════════════════════════════════════╗\n";
    std::cout << "║   Lake Mburo Simulation Results                      ║\n";
    std::cout << "╠══════════════════════════════════════════════════════╣\n";
    std::cout << "║ Arrival trace : " << std::left << std::setw(37) << arrival_file << "║\n";
    std::cout << "║ Service trace : " << std::left << std::setw(37) << service_file << "║\n";
    std::cout << "╠══════════════════════════════════════════════════════╣\n";
    std::cout << std::fixed << std::setprecision(4) << std::right;
    std::cout << "║ Cars simulated         : " << std::setw(27) << st.n_cars        << " ║\n";
    std::cout << "║ Mean service time      : " << std::setw(27) << st.mean_stime     << " ║\n";
    std::cout << "║ Server utilization (ρ) : " << std::setw(27) << st.utilization    << " ║\n";
    std::cout << "║ Mean queueing delay Wq : " << std::setw(27) << st.mean_qdelay    << " ║\n";
    std::cout << "║ Std Dev of Wq          : " << std::setw(27) << st.stddev_qdelay  << " ║\n";
    std::cout << "║ Mean sojourn time W    : " << std::setw(27) << st.mean_wtime     << " ║\n";
    std::cout << "║ Mean queue length Lq   : " << std::setw(27) << st.mean_queue_len << " ║\n";
    std::cout << "╚══════════════════════════════════════════════════════╝\n\n";
}

void append_csv(const SimStats &st,
                const std::string &arrival_file,
                const std::string &service_file,
                const std::string &csv_path) {
    // Check if file exists to write header
    std::ifstream check(csv_path.c_str());
    bool write_header = !check.good();
    check.close();

    std::ofstream f(csv_path.c_str(), std::ios::app);
    if (write_header) {
        f << "arrival_file,service_file,n_cars,mean_stime,utilization,"
          << "mean_Wq,stddev_Wq,mean_W,mean_Lq\n";
    }
    f << std::fixed << std::setprecision(6);
    f << arrival_file << "," << service_file << ","
      << st.n_cars << "," << st.mean_stime << "," << st.utilization << ","
      << st.mean_qdelay << "," << st.stddev_qdelay << ","
      << st.mean_wtime << "," << st.mean_queue_len << "\n";
    f.close();
}

// ─── Main ─────────────────────────────────────────────────────────────────────
int main(int argc, char *argv[]) {
    if (argc < 3) {
        std::cerr << "Usage: " << argv[0]
                  << " <arrival_trace> <service_trace> [--verbose]\n";
        std::cerr << "Example:\n";
        std::cerr << "  " << argv[0]
                  << " ../traces/arrivals_lambda_050.txt"
                  << " ../traces/service_exponential.txt\n";
        return 1;
    }

    std::string arrival_file = argv[1];
    std::string service_file = argv[2];
    bool verbose = (argc >= 4 && std::string(argv[3]) == "--verbose");

    std::cout << "=== Lake Mburo National Park Entry Queue Simulator ===\n";
    std::cout << "Loading traces...\n";

    std::vector<double> inter_arrivals, service_times;

    if (!load_trace(arrival_file, inter_arrivals)) return 1;
    if (!load_trace(service_file,  service_times))  return 1;

    std::cout << "  Arrival trace: " << inter_arrivals.size() << " records\n";
    std::cout << "  Service trace: " << service_times.size()  << " records\n";

    if (inter_arrivals.empty() || service_times.empty()) {
        std::cerr << "ERROR: Empty trace file.\n";
        return 1;
    }

    SimStats results = run_simulation(inter_arrivals, service_times, verbose);
    print_results(results, arrival_file, service_file);
    append_csv(results, arrival_file, service_file, "../results/results.csv");

    std::cout << "CSV result appended to ../results/results.csv\n";
    return 0;
}