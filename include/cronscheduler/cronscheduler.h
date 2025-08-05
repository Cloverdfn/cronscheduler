#pragma once

#include "../croncpp/croncpp.h"
#include "../ctpl_stl.h"
#include <unordered_map>
#include <atomic>
#include <mutex>
#include <thread>
#include <condition_variable>
#include <chrono>
#include <functional>
#include <string>
#include <memory>

namespace cronscheduler {

struct Job {
    size_t id;
    std::string cron_expr;
    cron::cronexpr cron;
    std::function<void()> task;
    std::chrono::system_clock::time_point next_time;
};

class Scheduler {
public:
    explicit Scheduler(size_t thread_count = 4)
        : pool(thread_count)
    {}

    ~Scheduler() {
        stop();
    }

    size_t add_job(const std::string& expr, std::function<void()> job) {
        cron::cronexpr cron = cron::make_cron(expr);
        auto now = std::chrono::system_clock::now();
        auto next = cron::cron_next(cron, now);

        std::lock_guard<std::mutex> lock(jobs_mutex);
        size_t id = job_id_gen++;
        jobs[id] = Job{id, expr, cron, std::move(job), next};
        return id;
    }

    void remove_job(size_t job_id) {
        std::lock_guard<std::mutex> lock(jobs_mutex);
        jobs.erase(job_id);
    }

    void start() {
        if (running) return;
        running = true;
        loop_thread = std::thread([this]{
            while (running) {
                auto now = std::chrono::system_clock::now();
                {
                    std::lock_guard<std::mutex> lock(jobs_mutex);
                    for (auto& [id, job] : jobs) {
                        if (now >= job.next_time) {
                            pool.push([task = job.task](int){ 
                                try { task(); } catch (...) {/* swallow or log */} 
                            });
                            job.next_time = cron::cron_next(job.cron, now + std::chrono::seconds(1));
                        }
                    }
                }
                std::unique_lock<std::mutex> lk(cv_mutex);
                cv.wait_for(lk, std::chrono::seconds(1), [this]{ return !running; });
            }
        });
    }

    void stop() {
        running = false;
        cv.notify_all();
        if (loop_thread.joinable()) loop_thread.join();
    }

    Scheduler(const Scheduler&) = delete;
    Scheduler& operator=(const Scheduler&) = delete;

private:
    ctpl::thread_pool pool;
    std::unordered_map<size_t, Job> jobs;
    std::atomic<size_t> job_id_gen{1};
    std::mutex jobs_mutex;

    std::thread loop_thread;
    std::atomic<bool> running{false};
    std::condition_variable cv;
    std::mutex cv_mutex;
};

} // namespace cronscheduler