#include "config_manager.h"
#include <fstream>
#include <iostream>

using json = nlohmann::json;

std::string filename = "/home/pi/fd/ecu.json";
std::string oldfile;
bool changed = false;
bool parsefile = true;
cfg_t cfg;
std::mutex m1;

void from_json(const json& j, cfg_t& c) {
    j.at("channel").get_to(c.channel);
    j.at("baudrate").get_to(c.baudrate);
    j.at("sample_point").get_to(c.sample_point);
    j.at("dbitrate").get_to(c.dbitrate);
    j.at("dsample_point").get_to(c.dsample_point);
    j.at("fd").get_to(c.fd);
    j.at("ECUID").get_to(c.ECUID);
    j.at("FileSize").get_to(c.FileSize);
}

void set_cancfg() {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Cannot open config file: " << filename << std::endl;
        return;
    }

    std::string file_content((std::istreambuf_iterator<char>(file)),
                             std::istreambuf_iterator<char>());
    file.close();

    if (oldfile.empty()) {
        oldfile = file_content;
    }

    if (oldfile != file_content) {
        oldfile = file_content;
        changed = true;
        parsefile = true;
    }

    if (parsefile) {
        try {
            json config_json = json::parse(file_content);
            std::lock_guard<std::mutex> lock(m1);
            config_json.get_to(cfg);
            parsefile = false;
        } catch (const std::exception& e) {
            std::cerr << "Error parsing JSON: " << e.what() << std::endl;
        }
    }
}
