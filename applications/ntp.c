/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-12-11     Song       the first version
 */
#include <rtthread.h>
#include <sys/socket.h>
#include <netdb.h>
#include <string.h>
#include <time.h>
#include <finsh.h>
#include <sys/time.h>   // for struct timeval, settimeofday
#include <stdlib.h>     // for atoi

#define NTP_SERVER      "192.168.1.125" // 本地Windows电脑NTP服务
#define NTP_PORT        123
#define NTP_SYNC_DEF_INTERVAL (10 * RT_TICK_PER_SECOND) // 默认10秒同步一次
#define NTP_SYNC_MIN_INTERVAL (60 * RT_TICK_PER_SECOND)   // 最小1分钟
#define NTP_SYNC_MAX_INTERVAL (24*3600 * RT_TICK_PER_SECOND) // 最大24小时

static rt_tick_t ntp_sync_interval = NTP_SYNC_DEF_INTERVAL;
static rt_thread_t ntp_tid = RT_NULL;

// NTP时间戳起点：1900-01-01 00:00:00
#define NTP_TIMESTAMP_DELTA 2208988800UL

static int sntp_get_time(time_t *timestamp)
{
    int sockfd, ret = -1;
    struct sockaddr_in server_addr;
    struct hostent *host;
    uint8_t ntp_packet[48] = {0};

    host = gethostbyname(NTP_SERVER);
    if (!host)
    {
        rt_kprintf("NTP: DNS resolve failed!\n");
        return -1;
    }

    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0)
    {
        rt_kprintf("NTP: socket error!\n");
        return -1;
    }

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(NTP_PORT);
    server_addr.sin_addr = *((struct in_addr *)host->h_addr);
    rt_memset(&(server_addr.sin_zero), 0, sizeof(server_addr.sin_zero));

    // 构造NTP请求包
    ntp_packet[0] = 0x1B; // LI=0, VN=3, Mode=3 (client)

    // 发送NTP请求
    sendto(sockfd, ntp_packet, sizeof(ntp_packet), 0, (struct sockaddr *)&server_addr, sizeof(server_addr));

    // 接收NTP响应
    struct timeval timeout = {2, 0}; // 2秒超时
    setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
    int recv_len = recvfrom(sockfd, ntp_packet, sizeof(ntp_packet), 0, RT_NULL, RT_NULL);
    if (recv_len == 48)
    {
        uint32_t sec = (ntp_packet[40] << 24) | (ntp_packet[41] << 16) | (ntp_packet[42] << 8) | ntp_packet[43];
        *timestamp = sec - NTP_TIMESTAMP_DELTA;
        ret = 0;
    }
    else
    {
        rt_kprintf("NTP: recv timeout or error!\n");
    }
    closesocket(sockfd);
    return ret;
}

typedef struct
{
    int year;
    int month;
    int day;
    int hour;
    int min;
    int sec;
} my_rtc_time_t;

static my_rtc_time_t g_sys_time = {1970, 1, 1, 0, 0, 0};

static void print_my_sys_time(const char *tag)
{
    rt_kprintf("%s: %04d-%02d-%02d %02d:%02d:%02d\n", tag, g_sys_time.year, g_sys_time.month, g_sys_time.day, g_sys_time.hour, g_sys_time.min, g_sys_time.sec);
}

static void ntp_sync_thread(void *parameter)
{
    rt_kprintf("[调试] ntp_sync_thread 线程已启动\n");
    rt_thread_mdelay(5000); // 启动后延时5秒，等待网卡初始化
    while (1)
    {
        print_my_sys_time("同步前自定义系统时间");
        time_t ntp_time;
        if (sntp_get_time(&ntp_time) == 0)
        {
            struct tm *ntm = localtime(&ntp_time);
            rt_kprintf("NTP: %04d-%02d-%02d %02d:%02d:%02d\n", ntm->tm_year+1900, ntm->tm_mon+1, ntm->tm_mday, ntm->tm_hour, ntm->tm_min, ntm->tm_sec);
            g_sys_time.year = ntm->tm_year+1900;
            g_sys_time.month = ntm->tm_mon+1;
            g_sys_time.day = ntm->tm_mday;
            g_sys_time.hour = ntm->tm_hour;
            g_sys_time.min = ntm->tm_min;
            g_sys_time.sec = ntm->tm_sec;
            rt_kprintf("NTP: 自定义系统时间已同步\n");
        }
        else
        {
            rt_kprintf("NTP: 同步失败\n");
        }
        print_my_sys_time("同步后自定义系统时间");
        rt_thread_mdelay(ntp_sync_interval);
    }
}

// 启动NTP同步线程命令，可选同步周期（单位小时）
int ntp_sync_start(int argc, char **argv)
{
    rt_kprintf("[调试] ntp_sync_start 被调用\n");
    if (ntp_tid)
    {
        rt_kprintf("NTP: 已在运行\n");
        return 0;
    }
    if (argc > 1)
    {
        int hour = atoi(argv[1]);
        if (hour == 1 || hour == 6 || hour == 12 || hour == 24)
            ntp_sync_interval = hour * 3600 * RT_TICK_PER_SECOND;
        else
            ntp_sync_interval = NTP_SYNC_DEF_INTERVAL;
    }
    ntp_tid = rt_thread_create("ntp_sync", ntp_sync_thread, RT_NULL, 2048, 20, 10);
    if (ntp_tid)
        rt_thread_startup(ntp_tid);
    else
        rt_kprintf("[调试] ntp_sync 线程创建失败\n");
    return 0;
}
MSH_CMD_EXPORT(ntp_sync_start, 启动NTP同步线程 [周期h]);

static int ntp_sync_once(int argc, char **argv)
{
    rt_kprintf("[手动] NTP同步开始\n");
    time_t ntp_time;
    if (sntp_get_time(&ntp_time) == 0)
    {
        struct tm *ntm = localtime(&ntp_time);
        rt_kprintf("NTP: %04d-%02d-%02d %02d:%02d:%02d\n", ntm->tm_year+1900, ntm->tm_mon+1, ntm->tm_mday, ntm->tm_hour, ntm->tm_min, ntm->tm_sec);
        g_sys_time.year = ntm->tm_year+1900;
        g_sys_time.month = ntm->tm_mon+1;
        g_sys_time.day = ntm->tm_mday;
        g_sys_time.hour = ntm->tm_hour;
        g_sys_time.min = ntm->tm_min;
        g_sys_time.sec = ntm->tm_sec;
        rt_kprintf("NTP: 自定义系统时间已同步\n");
    }
    else
    {
        rt_kprintf("NTP: 同步失败\n");
    }
    return 0;
}
MSH_CMD_EXPORT(ntp_sync_once, 手动NTP同步一次);
