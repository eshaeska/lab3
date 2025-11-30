#include <iostream>
#include <thread>
#include <vector>
#include <string>
#include <syncstream>
#include <barrier>
#include <optional>
#include <unordered_map>

using Task = std::optional<std::pair<char, int>>;

void f(char label, int i) {
    std::osyncstream out(std::cout);
    out << "From set " << label << " action " << i << " executed." << std::endl;
    out.flush();
}

int main() {
    const int nt = 7;

    const std::vector<std::vector<char>> timeline_raw = {
        {'a','a','a','a','a','a','a'},
        {'b','b','b','b','b','b','b'},
        {'b','c','c','c','c','c','c'},
        {'c','c','d','d','d','d','d'},
        {'d','d','d','d','e','e','e'},
        {'e','e','e','e','e','f','f'},
        {'f','f','f','f','g','g','g'},
        {'g','g','h','h','h','h','i'},
        {'i','i','i','i','i','i','i'},
        {'j','j','j','j','j','j','j'},
        {'j'}
    };

    const std::vector<std::pair<char, int>> sizes = {
        {'a',7}, {'b',8}, {'c',8}, {'d',9},
        {'e',8}, {'f',6}, {'g',5}, {'h',4},
        {'i',8}, {'j',8}
    };

    std::unordered_map<char, int> total_size;
    for (auto& p : sizes) total_size[p.first] = p.second;

    const int steps = static_cast<int>(timeline_raw.size());
    std::vector<std::vector<Task>> tasks_per_thread(nt, std::vector<Task>(steps, std::nullopt));

    std::unordered_map<char, int> counters;
    for (auto& p : sizes) counters[p.first] = 0;

    for (int step = 0; step < steps; ++step) {
        const auto& row = timeline_raw[step];
        int len = static_cast<int>(row.size());
        for (int slot = 0; slot < nt; ++slot) {
            if (slot < len) {
                char lbl = row[slot];
                counters[lbl]++;
                int idx = counters[lbl];
                tasks_per_thread[slot][step] = std::make_pair(lbl, idx);
            }
            else {
                tasks_per_thread[slot][step] = std::nullopt;
            }
        }
    }

    std::barrier<> start_barrier(nt + 1);
    std::barrier<> end_barrier(nt + 1);

    {
        std::osyncstream out(std::cout);
        out << "Computation started." << std::endl;
        out.flush();
    }

    std::vector<std::thread> workers;
    workers.reserve(nt);

    for (int tid = 0; tid < nt; ++tid) {
        workers.emplace_back([tid, steps, &start_barrier, &end_barrier, &tasks_per_thread]() {
            for (int step = 0; step < steps; ++step) {
                start_barrier.arrive_and_wait();
                const Task& t = tasks_per_thread[tid][step];
                if (t.has_value()) f(t->first, t->second);
                end_barrier.arrive_and_wait();
            }
            });
    }

    for (int step = 0; step < steps; ++step) {
        start_barrier.arrive_and_wait();
        end_barrier.arrive_and_wait();
    }

    for (auto& th : workers) if (th.joinable()) th.join();

    {
        std::osyncstream out(std::cout);
        out << "Computation completed." << std::endl;
        out.flush();
    }

    return 0;
}