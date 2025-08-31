#pragma once
#include <string>
#include <mutex>
#include "nlohmann/json.hpp"

struct cfg_t {
    std::string channel;
    int baudrate;
    double sample_point;
    int dbitrate;
    double dsample_point;
    bool fd;
    std::string ECUID;
    int FileSize;
};

extern std::string filename;
extern std::string oldfile;
extern bool changed;
extern bool parsefile;
extern cfg_t cfg;
extern std::mutex m1;

void set_cancfg();
