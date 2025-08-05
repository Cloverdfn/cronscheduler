#include "cronscheduler/cronscheduler.h"
#include <iostream>
#include <thread>

int main() {
    cronscheduler::Scheduler scheduler(4);

    scheduler.add_job("*/5 * * * * *", [](){
        std::cout << "[job1] 每5秒执行, 线程ID:" << std::this_thread::get_id() << std::endl;
    });
    scheduler.add_job("0 */1 * * * *", [](){
        std::cout << "[job2] 每分钟执行, 线程ID:" << std::this_thread::get_id() << std::endl;
    });

    scheduler.start();

    std::this_thread::sleep_for(std::chrono::minutes(3));
    scheduler.stop();
    return 0;
}