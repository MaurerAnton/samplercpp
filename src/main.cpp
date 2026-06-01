// samplercpp - C++ shell visualization tool (port of sampler)
// Displays sparklines, bar charts, gauges from shell command output

#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <string>
#include <vector>
#include <deque>
#include <map>
#include <fstream>
#include <sstream>
#include <thread>
#include <chrono>
#include <atomic>
#include <cmath>
#include <algorithm>
#include <termios.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include <signal.h>

static const char* VERSION = "0.1.0";
static std::atomic<bool> running(true);
static struct termios origTerm;
static const char *R="\033[0m",*B="\033[1m",*D="\033[2m",*C="\033[36m",*G="\033[32m",*Y="\033[33m",*RD="\033[31m",*M="\033[35m";

static void enableRaw() { struct termios t; tcgetattr(0,&t); origTerm=t; t.c_lflag&=~(ECHO|ICANON); t.c_cc[VMIN]=0;t.c_cc[VTIME]=1;tcsetattr(0,TCSANOW,&t); }
static void disableRaw() { tcsetattr(0,TCSANOW,&origTerm); }

struct Item {
    std::string label, cmd, type; /* sparkline, barchart, gauge, text */
    double rateMs = 1000; int sampleSize = 60;
    std::deque<double> values; double lastVal = 0;
    double minVal = 1e18, maxVal = -1e18;
};

static std::vector<Item> parseConfig(const std::string& path) {
    std::vector<Item> items;
    std::ifstream f(path); if (!f) return items;
    std::string line; Item cur;
    while (std::getline(f, line)) {
        if (line.back()=='\r') line.pop_back();
        size_t s=0; while (s<line.size() && line[s]==' ') s++;
        if (s>=line.size() || line[s]=='#') continue;
        std::string rest = line.substr(s);
        size_t col = rest.find(':'); if (col==std::string::npos) continue;
        std::string key = rest.substr(0,col);
        std::string val = rest.substr(col+1);
        while (!val.empty() && val[0]==' ') val=val.substr(1);

        if (key == "label" || key == "name") {
            if (!cur.label.empty()) items.push_back(cur);
            cur = Item(); cur.label = val;
        } else if (key == "cmd" || key == "command" || key == "run") cur.cmd = val;
        else if (key == "type") cur.type = val;
        else if (key == "rate-ms" || key == "rate_ms") cur.rateMs = atof(val.c_str());
        else if (key == "sample-size") cur.sampleSize = atoi(val.c_str());
    }
    if (!cur.label.empty()) items.push_back(cur);
    return items;
}

static double execCmd(const std::string& cmd) {
    std::string full = cmd + " 2>/dev/null";
    FILE* f = popen(full.c_str(), "r");
    if (!f) return 0;
    char buf[64];
    if (fgets(buf, sizeof(buf), f)) { pclose(f); return atof(buf); }
    pclose(f); return 0;
}

/* Sparkline: ▁▂▃▄▅▆▇█ */
static const char* sparkChars = " ▁▂▃▄▅▆▇█";
static std::string sparkline(const std::deque<double>& vals, int width, double min, double max) {
    if (vals.empty()) return std::string(width, ' ');
    double range = max - min; if (range == 0) range = 1;
    std::string out;
    for (size_t i = 0; i < vals.size() && (int)out.size() < width; i++) {
        int idx = (int)((vals[i] - min) / range * 8);
        if (idx < 0) idx = 0; if (idx > 8) idx = 8;
        out += sparkChars[idx];
    }
    while ((int)out.size() < width) out = " " + out;
    return out;
}

/* Bar chart */
static std::string barchart(double val, double max, int width) {
    std::string bar = "█";
    int filled = (int)(val / max * width);
    if (filled > width) filled = width; if (filled < 0) filled = 0;
    std::string out;
    for (int i = 0; i < filled; i++) out += "█";
    while ((int)out.size() < width) out += " ";
    return out;
}

/* Gauge */
static std::string gauge(double val, double max, int width, const char* color) {
    int filled = (int)(val / max * width);
    if (filled > width) filled = width; if (filled < 0) filled = 0;
    std::string out;
    for (int i = 0; i < filled; i++) out += "█";
    out += RD; for (int i = filled; i < width; i++) out += "█"; out += R;
    return out;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        fprintf(stderr, "samplercpp %s - shell visualization tool\n", VERSION);
        fprintf(stderr, "Usage: samplercpp <config.yml>\n");
        return 1;
    }

    auto items = parseConfig(argv[1]);
    if (items.empty()) {
        /* Default demo */
        items.push_back({"CPU Usage", "top -bn1 | grep 'Cpu' | awk '{print $2}' | cut -d'%' -f1", "sparkline"});
        items.push_back({"Memory", "free | grep Mem | awk '{print $3/$2 * 100}'", "gauge"});
        items.push_back({"Load", "uptime | awk -F'load average:' '{print $2}' | cut -d',' -f1", "barchart"});
    }

    signal(SIGINT, [](int){ running=false; });
    enableRaw(); atexit(disableRaw);

    int selected = 0;

    std::thread refresh([&]() {
        while (running) {
            /* Update all items */
            for (auto& item : items) {
                double v = execCmd(item.cmd);
                item.values.push_back(v);
                while ((int)item.values.size() > item.sampleSize) item.values.pop_front();
                item.lastVal = v;
                if (v < item.minVal) item.minVal = v;
                if (v > item.maxVal) item.maxVal = v;
            }

            /* Render */
            printf("\033[2J\033[H");
            printf("%s%s samplercpp %s%s  %s[q:quit|↑↓:select]%s\n\n", B, C, VERSION, R, D, R);

            for (size_t i = 0; i < items.size(); i++) {
                auto& item = items[i];
                int w = 80; /* terminal width approximation */
                if ((int)i == selected) printf("\033[7m");

                printf("%s%s%s", C, item.label.c_str(), R);
                printf("%s", (int)i == selected ? "\033[0m" : "");
                printf("  \033[33m%.2f\033[0m", item.lastVal);

                if (item.type == "sparkline" || item.type.empty()) {
                    std::string sp = sparkline(item.values, 40, item.minVal, item.maxVal);
                    printf("  %s%s%s  [%.1f...%.1f]\n", G, sp.c_str(), R, item.minVal, item.maxVal);
                } else if (item.type == "barchart") {
                    double mx = item.maxVal > 0 ? item.maxVal : 100;
                    std::string bar = barchart(item.lastVal, mx, 40);
                    printf("  %s%s%s\n", G, bar.c_str(), R);
                } else if (item.type == "gauge") {
                    std::string g = gauge(item.lastVal, 100, 40, G);
                    printf("  %s\n", g.c_str());
                } else {
                    printf("  %s\n", item.type.c_str());
                }
            }
            fflush(stdout);
            std::this_thread::sleep_for(std::chrono::milliseconds(std::max(200L, (long)items[0].rateMs)));
        }
    });

    while (running) {
        char c = getchar();
        if (c == 'q' || c == 27) running = false;
        else if (c == 'A' && selected > 0) selected--;
        else if (c == 'B' && selected < (int)items.size()-1) selected++;
    }

    refresh.join();
    printf("\033[2J\033[H");
    return 0;
}
