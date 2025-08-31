#include <iostream>
#include <thread>
#include "can_interface.h"

int main() {
    std::cout << "Starting CAN reader...\n";
    std::thread t1(data_monitor);
    std::thread t2(data_reader);
    std::thread t3(filesize_check);
    t1.join();
    t2.join();
    t3.join();
    return 0;
}
