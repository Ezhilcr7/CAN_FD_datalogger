#include "can_interface.h"
#include "config_manager.h"
#include <linux/can.h>
#include <linux/can/raw.h>
#include <net/if.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#include <cstring>
#include <iostream>
#include <fstream>
#include <chrono>
#include<sstream>
#include <thread>
using namespace std;
namespace fs = std::filesystem;
const std::string LOG_FILE = "can_raw_log.bin";
int maxfile_size;
//#define CAN_SFF_MASK 0x7FF;
int bring_up_interface() {
    std::system("sudo ip link set can0 down");
    std::system("sudo ip link set can1 down");
    string cmd;
    if(cfg.baudrate!=0)
    {
    std::ostringstream oss;
    std::lock_guard<std::mutex> lock(m1);
    oss << "sudo ip link set " <<cfg.channel <<" up type can "
            << "bitrate " << cfg.baudrate
            << " dbitrate 2000000 fd on restart-ms 100";
    cmd=oss.str();
    std::cout << "cmd: " << cmd << std::endl;
    return system(cmd.c_str());
    }
    return 0;
}

void data_monitor() {
    cout<<"Thread 2"<<endl;
    while (true) {
        set_cancfg();
        sleep(5);
    }
}
void filesize_check()
{
    while(1)
    {
    if (fs::exists(LOG_FILE) && cfg.FileSize!=0) 
    {
        auto size = fs::file_size(LOG_FILE);
         if (size >= maxfile_size) {
                std::ofstream ofs(LOG_FILE, std::ios::trunc); // truncate
            }
    }
    std::this_thread::sleep_for(std::chrono::seconds(5));
}
}
void data_reader() {
    while (true) {
        int s, ret;
        struct sockaddr_can addr;
        struct ifreq ifr;
        struct canfd_frame frame;

        if (bring_up_interface() != 0) {
            perror("CAN interface setup failed");
            sleep(2);
            continue;
        }
        maxfile_size=cfg.FileSize *1024 *1024;
        s = socket(PF_CAN, SOCK_RAW, CAN_RAW);
        if (s < 0) {
            perror("Socket creation failed");
            sleep(2);
            continue;
        }

        strncpy(ifr.ifr_name, cfg.channel.c_str(), IFNAMSIZ);
        if (ioctl(s, SIOCGIFINDEX, &ifr) < 0) {
            perror("SIOCGIFINDEX failed");
            close(s);
            sleep(2);
            continue;
        }

        int enable_canfd = 1;
        setsockopt(s, SOL_CAN_RAW, CAN_RAW_FD_FRAMES, &enable_canfd, sizeof(enable_canfd));
        //Filter ID
        struct can_filter rfilter[1];
        if(!(cfg.ECUID.empty()) && cfg.ECUID.length()>5) //extended can
        {
        rfilter[0].can_id = std::stoi(cfg.ECUID, nullptr, 0);
        rfilter[0].can_id &= CAN_EFF_MASK; 
        rfilter[0].can_mask = CAN_EFF_MASK;
        setsockopt(s, SOL_CAN_RAW, CAN_RAW_FILTER, &rfilter, sizeof(rfilter));
        }
        else if (!(cfg.ECUID.empty()) && cfg.ECUID.length()<=5)   //standard can
        {
        rfilter[0].can_id = std::stoi(cfg.ECUID, nullptr, 0);
        rfilter[0].can_id &= CAN_SFF_MASK; 
        rfilter[0].can_mask = CAN_SFF_MASK;
        setsockopt(s, SOL_CAN_RAW, CAN_RAW_FILTER, &rfilter, sizeof(rfilter));
        }

        addr.can_family = AF_CAN;
        addr.can_ifindex = ifr.ifr_ifindex;
        if (bind(s, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
            perror("Bind failed");
            close(s);
            sleep(2);
            continue;
        }

        //FILE* logf = fopen("can_raw_log.bin", "ab");
        std::ofstream logf(LOG_FILE, std::ios::app);
        if (!logf) {
            perror("Failed to open log file");
            close(s);
            sleep(2);
            continue;
        }

        fd_set readfds;
        struct timeval timeout;

        while (true) {
            timeout.tv_sec = 0;
            timeout.tv_usec = 10; //microseconds
            FD_ZERO(&readfds);
            FD_SET(s, &readfds);

            ret = select(s + 1, &readfds, NULL, NULL, &timeout);
            if (ret < 0) {
                perror("select failed");
                continue;
            }

            if (changed) {
                changed = false;
                break;
            }

            if (FD_ISSET(s, &readfds)) {
                ssize_t nbytes = read(s, &frame, sizeof(frame));
                if (nbytes < 0) {
                    perror("Read failed");
                    continue;
                }
                logf.write(reinterpret_cast<const char*>(&frame), sizeof(frame));
                logf.flush();
                std::cout << "Data Logged successfully\n";
            }
        }

        logf.close();
        close(s);
    }
}
