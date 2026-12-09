/* Device copy of the 21H461 owner collector. The measurement snapshot stays frozen. */
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netinet/in.h>
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/sysctl.h>
#include <sys/wait.h>
#include <unistd.h>
#include <zlib.h>

extern void nativeOsLogWritePass(const char *directory, unsigned pass);
extern char **environ;

static void sendLog(const char *line)
{
    sysctlbyname("debug.elish_owner_log", NULL, NULL, (void *)line, strlen(line));
}

static void sendLaunchdLog(void)
{
    static off_t previous;
    FILE *log = fopen("/private/var/log/com.apple.xpc.launchd/launchd.log", "r");
    if (!log) return;
    if (fseeko(log, 0, SEEK_END) == 0) {
        off_t end = ftello(log);
        if (end >= 0) {
            off_t start = previous > end ? 0 : previous;
            if (end - start > 32768) start = end - 32768;
            if (fseeko(log, start, SEEK_SET) == 0) {
                char line[740], message[768];
                while (ftello(log) < end && fgets(line, sizeof(line), log)) {
                    if (!strstr(line, "SpringBoard") && !strstr(line, "backboardd") &&
                        !strstr(line, "budd") && !strstr(line, "Setup")) continue;
                    snprintf(message, sizeof(message), "launchd: %s", line);
                    sendLog(message);
                }
                previous = end;
            }
        }
    }
    fclose(log);
}

static int wifiEnabled(void)
{
    const char *enabled = getenv("ELISH_WIFI_SUPPLICANT");
    if (enabled) return strcmp(enabled, "1") == 0;

    char args[1024];
    size_t size = sizeof(args);
    if (sysctlbyname("kern.bootargs", args, &size, NULL, 0) != 0) return 0;
    args[sizeof(args) - 1] = '\0';
    char *rest = args;
    int result = 0;
    for (char *arg; (arg = strsep(&rest, " \t")) != NULL;) {
        if (strncmp(arg, "elish-wifi-svc=", sizeof("elish-wifi-svc=") - 1) == 0)
            result = strcmp(arg, "elish-wifi-svc=1") == 0;
    }
    return result;
}

static int launchdStarted(void)
{
    int mib[] = {CTL_KERN, KERN_PROC, KERN_PROC_PID, 1};
    struct kinfo_proc init;
    size_t size = sizeof(init);
    return sysctl(mib, 4, &init, &size, NULL, 0) == 0 && size == sizeof(init) &&
           strcmp(init.kp_proc.p_comm, "launchd") == 0;
}

static void pollWifi(pid_t *child, int *reportedAddress)
{
    char line[128];
    if (*child > 0) {
        int status;
        pid_t result = waitpid(*child, &status, WNOHANG);
        if (result == *child || (result < 0 && errno == ECHILD)) {
            if (result == *child) {
                snprintf(line, sizeof(line), "wpa_supplicant exited status=0x%x", status);
                sendLog(line);
            }
            *child = 0;
            *reportedAddress = 0;
            return;
        }
    } else {
        if (!launchdStarted() || !if_nametoindex("en0")) return;
        /* gts7xlwifi uses this addon path and backend; sheng routes output to syslog. */
        static char supplicant[] = "/private/var/ngpu/wifi-bin/unixnu-wpa_supplicant";
        char *const args[] = {supplicant, "-Dsheng", "-ien0",
                              "-c/private/var/ngpu/etc/wifi/wpa_supplicant.conf", "-s", NULL};
        int error = posix_spawn(child, supplicant, NULL, NULL, args, environ);
        if (error) {
            *child = 0;
            snprintf(line, sizeof(line), "wpa_supplicant spawn failed: %s", strerror(error));
        } else {
            snprintf(line, sizeof(line), "wpa_supplicant started pid=%d interface=en0", *child);
        }
        sendLog(line);
        return;
    }

    struct ifaddrs *addresses;
    if (*reportedAddress || getifaddrs(&addresses) != 0) return;
    for (const struct ifaddrs *ifa = addresses; ifa; ifa = ifa->ifa_next) {
        if (!ifa->ifa_addr || ifa->ifa_addr->sa_family != AF_INET || strcmp(ifa->ifa_name, "en0") != 0)
            continue;
        const struct in_addr *address = &((const struct sockaddr_in *)ifa->ifa_addr)->sin_addr;
        char ip[INET_ADDRSTRLEN];
        if (address->s_addr == INADDR_ANY || IN_LINKLOCAL(ntohl(address->s_addr)) ||
            !inet_ntop(AF_INET, address, ip, sizeof(ip))) continue;
        snprintf(line, sizeof(line), "en0 IPv4=%s", ip);
        sendLog(line);
        *reportedAddress = 1;
        break;
    }
    freeifaddrs(addresses);
}

int main(int argc, char **argv)
{
    (void)argc;
    if (getpid() == 1) {
        static char collector[] = "/private/var/ngpu/bin/adrenoprobed";
        static char launchd[] = "/sbin/launchd";
        char *const childArgv[] = {collector, NULL};
        pid_t child;
        if (posix_spawn(&child, collector, NULL, NULL, childArgv, environ) != 0)
            sendLog("could not start root collector");
        argv[0] = launchd;
        execve(launchd, argv, environ);
        sendLog("could not hand PID 1 to original launchd");
        return 126;
    }
    unsigned long sent = 0;
    if (geteuid() != 0) return 1;
    int lock = open("/private/var/ngpu/elish-oslog.lock", O_CREAT | O_RDWR | O_CLOEXEC, 0600);
    if (lock < 0 || flock(lock, LOCK_EX | LOCK_NB) != 0) return 1;
    sendLog("root collector started");
    const int wifi = wifiEnabled();
    pid_t supplicant = 0;
    int reportedAddress = 0;
    for (unsigned pass = 1;; ++pass) {
        if (wifi) {
            for (unsigned elapsed = 0; elapsed < 45; elapsed += 3) {
                pollWifi(&supplicant, &reportedAddress);
                sleep(3);
            }
        } else {
            sleep(45);
        }
        nativeOsLogWritePass("/private/var/ngpu", pass);
        gzFile file = gzopen("/private/var/ngpu/oslog.txt.gz", "rb");
        if (!file) {
            sendLog("could not open unified-log snapshot");
            sendLaunchdLog();
            continue;
        }
        /* Match whole process names in the exporter header, never in the message. */
        unsigned long seen = 0;
        char line[768], process[32];
        while (gzgets(file, line, sizeof(line))) {
            if (!strchr(line, '\n')) {
                int ch;
                while ((ch = gzgetc(file)) != -1 && ch != '\n') {}
            }
            if (strncmp(line, "# no ", 5) == 0) {
                sendLaunchdLog();
            } else {
                if (sscanf(line, "%*f %*d %31s", process) != 1 ||
                    (strcmp(process, "SpringBoard") && strcmp(process, "backboardd") &&
                     strcmp(process, "budd") && strcmp(process, "Setup") && strcmp(process, "PreBoard") &&
                     strcmp(process, "com.apple.datamigrator") &&
                     (!wifi || (strcmp(process, "unixnu-wpa_supplicant") && strcmp(process, "unixnu-wpa_suppl"))))) continue;
                if (++seen <= sent) continue;
            }
            line[strcspn(line, "\r\n")] = '\0';
            sendLog(line);
        }
        gzclose(file);
        sent = seen;
    }
}
