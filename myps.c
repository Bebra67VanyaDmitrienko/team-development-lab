#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <unistd.h>

struct Process {
    int pid;
    int ppid;
    char state;
    long rss;
    char name[256];
    char cmd[300];
};

int is_number(char *str) {
    if (str == NULL || str[0] == '\0') {
        return 0;
    }
    for (int i = 0; str[i] != '\0'; i++) {
        if (str[i] < '0' || str[i] > '9') {
            return 0;
        }
    }
    return 1;
}

int compare_pid(const void *a, const void *b) {
    const struct Process *p1 = (const struct Process *)a;
    const struct Process *p2 = (const struct Process *)b;
    return p1->pid - p2->pid;
}

int main(int argc, char *argv[]) {
    if (argc > 1 && (strcmp(argv[1], "--version") == 0 || strcmp(argv[1], "-v") == 0)) {
        printf("myps 1.0.0\n");
        return 0;
    }
    
    if (argc > 1 && (strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "-h") == 0)) {
    printf("Usage: myps [--version|-v] [--help|-h]\n");
    printf("Displays active Linux processes.\n");
    return 0;
}
    char *filter_states = NULL;
    int filter_pid = -1;

    int opt;
    while ((opt = getopt(argc, argv, "s:p:")) != -1) {
        switch (opt) {
            case 's':
                filter_states = optarg;
                break;
            case 'p':
                if (!is_number(optarg)) {
                    fprintf(stderr, "Error: PID must be a number\n");
                    return 2;
                }
                filter_pid = atoi(optarg);
                break;
            default:
                fprintf(stderr, "Usage: %s [-s STATES] [-p PID]\n", argv[0]);
                return 2;
        }
    }

    DIR *proc_dir = opendir("/proc");
    if (proc_dir == NULL) {
        fprintf(stderr, "Error: cannot open /proc\n");
        return 1;
    }

    struct Process list[4096];
    int count = 0;

    struct dirent *entry;

    while ((entry = readdir(proc_dir)) != NULL) {
        if (is_number(entry->d_name)) {
            char path[512];
            snprintf(path, sizeof(path), "/proc/%s/status", entry->d_name);

            FILE *file = fopen(path, "r");

            if (file != NULL) {
                char name[256] = "";
                char state = '?';
                int ppid = 0;
                long rss = 0;

                char line[256];
                while (fgets(line, sizeof(line), file) != NULL) {
                    if (strncmp(line, "Name:", 5) == 0) {
                        sscanf(line, "Name:\t%255s", name);
                    }
                    else if (strncmp(line, "State:", 6) == 0) {
                        sscanf(line, "State:\t%c", &state);
                    }
                    else if (strncmp(line, "PPid:", 5) == 0) {
                        sscanf(line, "PPid:\t%d", &ppid);
                    }
                    else if (strncmp(line, "VmRSS:", 6) == 0) {
                        sscanf(line, "VmRSS:\t%ld", &rss);
                    }
                }

                fclose(file);

                snprintf(path, sizeof(path), "/proc/%s/cmdline", entry->d_name);
                FILE *cmd_file = fopen(path, "r");

                char cmd[300] = "";
                size_t len = 0;

                if (cmd_file != NULL) {
                    len = fread(cmd, 1, 60, cmd_file);
                    fclose(cmd_file);
                }

                if (len > 0) {
                    for (size_t i = 0; i < len; i++) {
                        if (cmd[i] == '\0') {
                            cmd[i] = ' ';
                        }
                    }
                    cmd[len] = '\0';
                    if (cmd[len - 1] == ' ') {
                        cmd[len - 1] = '\0';
                    }
                } else {
                    snprintf(cmd, sizeof(cmd), "[%s]", name);
                    cmd[60] = '\0';
                }

                list[count].pid = atoi(entry->d_name);
                list[count].ppid = ppid;
                list[count].state = state;
                list[count].rss = rss;
                strcpy(list[count].name, name);
                strcpy(list[count].cmd, cmd);
                count++;
            }
        }
    }

    closedir(proc_dir);

    qsort(list, count, sizeof(struct Process), compare_pid);

    if (filter_pid != -1) {
        int found = 0;
        for (int i = 0; i < count; i++) {
            if (list[i].pid == filter_pid) {
		found = 1;
                break;
            }
        }
        if (found == 0) {
            fprintf(stderr, "Error: process %d not found\n", filter_pid);
            return 3;
        }
    }

    printf("%-8s %-8s %-4s %8s %-16s %s\n", "PID", "PPID", "S", "RSS(KiB)", "NAME", "CMD");

    int shown = 0;
    for (int i = 0; i < count; i++) {
        int ok_pid = (filter_pid == -1 || list[i].pid == filter_pid);
        int ok_state = (filter_states == NULL || strchr(filter_states, list[i].state) != NULL);

        if (ok_pid && ok_state) {
            printf("%-8d %-8d %-4c %8ld %-16s %s\n",
                   list[i].pid, list[i].ppid, list[i].state, list[i].rss, list[i].name, list[i].cmd);
            shown++;
        }
    }

    printf("Total: %d\n", shown);

    return 0;
}
