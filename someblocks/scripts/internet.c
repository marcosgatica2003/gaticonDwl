#include <netinet/in.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <unistd.h>
#include <net/if.h>
#include <arpa/inet.h>
#include <sys/ioctl.h>
#include <linux/wireless.h>
#include <ifaddrs.h>

#define COLOR_CODE "^fg(83a598)"

static int getWifiSsid(const char*, char*, size_t);

int main (void) {
    struct ifaddrs *ifaddr, *ifa;
    char ip[INET_ADDRSTRLEN];
    char essid[64];
    int found = 0;

    if (getifaddrs(&ifaddr) == -1) { return 1; }

    for (ifa = ifaddr; ifa != NULL; ifa = ifa->ifa_next) {
        if(!ifa->ifa_addr || ifa->ifa_addr->sa_family != AF_INET)
            continue;

        if((ifa->ifa_flags & IFF_LOOPBACK)      || 
                    !(ifa->ifa_flags & IFF_UP)  || 
                    !(ifa->ifa_flags & IFF_RUNNING))
            continue;

        if (
            strncmp(ifa->ifa_name, "docker", 6) == 0 ||
            strncmp(ifa->ifa_name, "br-", 3 )   == 0 ||
            strncmp(ifa->ifa_name, "veth", 4)   == 0
            )
            continue;

        struct sockaddr_in* pAddr = (struct sockaddr_in *)ifa->ifa_addr;
        inet_ntop(AF_INET, &pAddr->sin_addr, ip, sizeof(ip));

        if(strncmp(ifa->ifa_name, "wl", 2) == 0) {
            if(getWifiSsid(ifa->ifa_name, essid, sizeof(essid))) {
                printf("%s %s: %s \n", COLOR_CODE, essid, ip);
            }
        } else {
            printf("%s ETH: %s \n", COLOR_CODE, ip);
        }
        found = 1;
        break;
    }

    freeifaddrs(ifaddr);
    return found ? 0 : 1;
}

static int getWifiSsid(const char* ifname, char* essid, size_t maxLen) {
    char cmd[64] = {0};
    snprintf(cmd, sizeof(cmd), "/bin/iw %s link 2>/dev/null", ifname);
    FILE *fp = popen(cmd, "r");
    if (!fp) return 0;
    char line[256] = {0};
    int found = 0;

    while (fgets(line, sizeof(line), fp)) {
        char *p = line;
        while (*p == ' ' || *p == '\t') p++; 

        if (strncmp(p, "SSID: ", 6) == 0) {
            p += 6;
            p[strcspn(p, "\r\n")] = '\0';
            if (*p != '\0') {
                strncpy(essid, p, maxLen - 1);
                essid[maxLen - 1] = '\0';
                found = 1;
                break;
            }
        }
    }

    pclose(fp);
    return found;
}
