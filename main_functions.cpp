#include <main_functions.h>
#include <fsm_variables.h>
#include <sstream>
#include <iostream>

int sessions = 0;
bool stop_while = false;
std::unordered_map<std::string, message_stats> m_s;

int message_contoller(const std::string &message)
{
    if (message == "0A0#6601" || message == "0A0#FF01")
    {
        state.store(RUN);
        std::cout << "Nuovo stato : RUN" << std::endl;
        return RUN;
    }
    if (message == "0A0#66FF")
    {
        state.store(IDLE);
        std::cout << "Nuovo stato : IDLE" << std::endl;
        return IDLE;
    }
    return -1;
}

void add_values_message(const std::string &id_m, const std::chrono::system_clock::time_point &now, std::unordered_map<std::string, message_stats> &stats_m)
{
    auto f = stats_m.find(id_m);
    if (f == stats_m.end())
    {
        message_stats ms;
        ms.count = 1;
        ms.last_received = now;
        ms.mean_time = 0.0;
        stats_m[id_m] = ms;
    }
    else
    {
        message_stats &ms = f->second; // vado al secondo elemento dell'entry nella mappa, in questo caso la struct salvata, con first era l'id
        double time_passed = std::chrono::duration_cast<std::chrono::milliseconds>(now - ms.last_received).count();
        ms.count++;
        ms.mean_time += (time_passed - ms.mean_time) / ms.count;
        ms.last_received = now;
    }
}

void write_message_to_file(std::ofstream &o, const std::string &id, const std::string &payload, const std::chrono::system_clock::time_point &n)
{
    std::time_t timestamp = std::chrono::system_clock::to_time_t(n);
    std::tm buf;
    localtime_r(&timestamp, &buf);
    auto precision_ms = std::chrono::duration_cast<std::chrono::milliseconds>(n.time_since_epoch()) % 1000;
    o << std::put_time(&buf, "%Y-%m-%d %H:%M:%S") << "."
      << std::setfill('0') << std::setw(3) << precision_ms.count()
      << "  " << id << "#" << payload << std::endl;
    o.flush();
}

int parsing_messages(std::string m, uint16_t &id, std::vector<uint16_t> &payload)
{
    int dim_m = m.size();
    id = 0;
    payload.clear();

    if (dim_m % 2 != 0 || dim_m > 20)
    {
        return -1;
    }

    size_t pos = m.find('#');

    if (pos == std::string::npos || pos + 1 >= dim_m)
    {
        return -1;
    }

    std::string id_tmp = m.substr(0, pos);
    std::string payload_tmp = m.substr(pos + 1);

    std::stringstream ss;
    ss << std::hex << id_tmp;
    ss >> id;

    for (int i = 0; i < payload_tmp.size(); i += 2)
    {
        uint16_t b;
        std::string bytes = payload_tmp.substr(i, 2);
        std::stringstream ss_bytes;
        ss_bytes << std::hex << bytes;
        ss_bytes >> b;
        payload.push_back(b);
    }

    return 1;
}

std::string string_payload_id(uint16_t &id_p, std::vector<uint16_t> &payload, bool i_p)
{
    if (!i_p)
    {
        std::stringstream ss;
        ss << std::hex << std::uppercase << std::setw(3) << std::setfill('0') << id_p;
        return ss.str();
    }
    else
    {
        std::string p;
        for (int i = 0; i < payload.size(); i++)
        {
            std::stringstream ss;
            ss << std::hex << std::setw(2) << std::setfill('0') << payload[i];
            p += ss.str();
        }
        return p;
    }
}

// creazione del file csv, e riempimento del file stesso
void csv(std::ofstream &csv_file, std::unordered_map<std::string, message_stats> &ms)
{
    csv_file << "ID " << "number_of_messages " << "mean_time\n";

    for (const auto &i : ms)
    {
        csv_file << i.first << " " << i.second.count << " " << i.second.mean_time << "\n";
    }
    csv_file.close();
}