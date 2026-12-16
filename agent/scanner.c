#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <curl/curl.h>
#include <stdbool.h>
#include <signal.h>

static volatile sig_atomic_t keep_running = 1;

static void handle_sigint(int sig) {
    (void)sig;
    keep_running = 0;
}

static void sleep_interruptible(int seconds) {
    for (int i = 0; i < seconds && keep_running; i++) {
        sleep(1);
    }
}

static int read_cpu_times(unsigned long long *total, unsigned long long *idle_all) {
    FILE *fp = fopen("/proc/stat", "r");
    if (!fp) {
        perror("Fehler beim Öffnen von /proc/stat");
        return -1;
    }

    unsigned long long user, nice, system, idle, iowait, irq, softirq, steal;
    int parsed = fscanf(
        fp,
        "cpu %llu %llu %llu %llu %llu %llu %llu %llu",
        &user, &nice, &system, &idle, &iowait, &irq, &softirq, &steal
    );
    fclose(fp);

    if (parsed < 4) {
        return -1;
    }

    *idle_all = idle + iowait;
    *total = user + nice + system + idle + iowait + irq + softirq + steal;
    return 0;
}

double get_cpu_usage(void) {
    unsigned long long total1 = 0, idle1 = 0;
    unsigned long long total2 = 0, idle2 = 0;

    if (read_cpu_times(&total1, &idle1) != 0) {
        return 0.0;
    }

    sleep(1);

    if (read_cpu_times(&total2, &idle2) != 0) {
        return 0.0;
    }

    unsigned long long total_diff = total2 - total1;
    unsigned long long idle_diff = idle2 - idle1;

    if (total_diff == 0) {
        return 0.0;
    }

    return ((double)(total_diff - idle_diff) / (double)total_diff)*100.0;
}

void get_ram_info(double *ram_used_mb, double *ram_total_mb) {
    FILE *fp = fopen("/proc/meminfo", "r");
    if (!fp) {
        perror("Fehler beim Öffnen von /proc/meminfo");
        *ram_used_mb = 0;
        *ram_total_mb = 0;
        return;
    }

    char line[256];
    long mem_total_kb = 0;
    long mem_available_kb = 0;

    while (fgets(line, sizeof(line), fp)) {
        if (sscanf(line, "MemTotal: %ld kB", &mem_total_kb) == 1) {
            continue;
        }
        if (sscanf(line, "MemAvailable: %ld kB", &mem_available_kb) == 1) {
            break;
        }
    }
    fclose(fp);
    *ram_total_mb = mem_total_kb / 1024.0;
    *ram_used_mb = (mem_total_kb - mem_available_kb) / 1024.0;
}

static bool port_exists(const int *ports, int count, int port) {
    for (int i = 0; i < count; i++) {
        if (ports[i] == port) {
            return true;
        }
    }
    return false;
}

int get_open_ports(int *ports, int max_ports) {
    FILE *fp = fopen("/proc/net/tcp", "r");
    if (!fp) {
        perror("Fehler beim Öffnen von /proc/net/tcp");
        return 0;
    }

    char line[256];
    int count = 0;

    if (!fgets(line, sizeof(line), fp)) {
        fclose(fp);
        return 0;
    }

    while (fgets(line, sizeof(line), fp) && count < max_ports) {
        unsigned int local_port = 0;
        unsigned int state = 0;

        int parsed = sscanf(
            line,
            " %*d: %*x:%x %*x:%*x %x",
            &local_port,
            &state
        );

        if (parsed == 2 && state == 0x0A) {
            if (!port_exists(ports, count, (int)local_port)) {
                ports[count++] = (int)local_port;
            }
        }
    }
    fclose(fp);
    return count;
}

int main(void) {

    signal(SIGINT, handle_sigint);
    signal(SIGTERM, handle_sigint);

    char hostname[128] = "unknown-host";
    gethostname(hostname, sizeof(hostname));
    hostname[sizeof(hostname) - 1] = '\0';

    curl_global_init(CURL_GLOBAL_DEFAULT); 
    CURL *curl = curl_easy_init();

    if (!curl) {
        fprintf(stderr, "Error initializing curl\n");
        curl_global_cleanup();
        return 1;
    }

    struct curl_slist *headers = NULL;
    headers = curl_slist_append(headers, "Content-Type: application/json");

    curl_easy_setopt(curl, CURLOPT_URL, "http://127.0.0.1:8000/api/scans");
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);

    printf("NetPulse-Agent starting on '%s' (Quit with Ctrl+C)\n", hostname);

    while (keep_running) {
        double cpu_usage = get_cpu_usage();
        if (!keep_running){
            break;
        }

        double ram_used = 0.0;
        double ram_total = 0.0;
        get_ram_info(&ram_used, &ram_total);

        int ports[64];
        int port_count = get_open_ports(ports, 64);
        char ports_json[256] = "[";
        size_t offset = 1;

        for (int i = 0; i < port_count; i++) {
            int written = snprintf(
                ports_json + offset,
                sizeof(ports_json) - offset,
                "%s%d",
                (i > 0) ? ", " : "",
                ports[i]
            );
            if (written > 0 && (size_t)written < sizeof(ports_json) - offset) {
                offset += (size_t)written;
            }
        }
        snprintf(ports_json + offset, sizeof(ports_json) - offset, "]");
        
        char json_payload[1024];
        snprintf(
            json_payload,
            sizeof(json_payload),
            "{"
            "\"hostname\": \"%s\","
            "\"cpu_usage\": %.2f,"
            "\"ram_used\": %.2f,"
            "\"ram_total\": %.2f,"
            "\"open_ports\": %s"
            "}",
            hostname,
            cpu_usage,
            ram_used,
            ram_total,
            ports_json
        ); 

        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, json_payload);
        CURLcode res = curl_easy_perform(curl);

        if (res != CURLE_OK) {
            fprintf(stderr, "Failed to send data: %s\n", curl_easy_strerror(res));
        } else {
            long http_code = 0;
            curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http_code);
            printf("\n[OK] HTTP %ld | CPU: %.2f%% | RAM: %.0f/%.0f MB | Ports: %d\n",
                   http_code, cpu_usage, ram_used, ram_total, port_count);
        }

        sleep_interruptible(9);
    }

    printf("\n NetPulse-Agent shutting down...\n");
    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);
    curl_global_cleanup();
    printf("NetPulse-Agent terminated.\n");
    return 0;

}



    
