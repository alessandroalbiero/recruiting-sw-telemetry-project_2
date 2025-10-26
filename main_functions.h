#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include <chrono>
#include <fstream>

struct message_stats
{
    int count;
    std::chrono::system_clock::time_point last_received;
    double mean_time;
};

extern int sessions;
extern bool stop_while;
extern std::unordered_map<std::string, message_stats> m_s;

int message_contoller(const std::string &message);
void add_values_message(const std::string &id_m, const std::chrono::system_clock::time_point &now, std::unordered_map<std::string, message_stats> &stats_m);
void write_message_to_file(std::ofstream &o, const std::string &id, const std::string &payload, const std::chrono::system_clock::time_point &n);
int parsing_messages(std::string m, uint16_t &id, std::vector<uint16_t> &payload);
std::string string_payload_id(uint16_t &id_p, std::vector<uint16_t> &payload, bool i_p);
void csv(std::ofstream &csv_file, std::unordered_map<std::string, message_stats> &ms);




