/*
 * Copyright (c) 2006-2025, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-12-10     RT-Thread    first version
 */

#include <rtthread.h>

#define DBG_TAG "main"
#define DBG_LVL DBG_LOG
#include <rtdbg.h>

// 只声明，不包含ntp.c，避免多重定义
extern int ntp_sync_start(int argc, char **argv);

int main(void)
{
    extern int ntp_sync_start(int argc, char **argv);
    ntp_sync_start(1, (char*[]){"ntp_sync_start", "1"}); // 禁止自动启动NTP同步线程
    return RT_EOK;
}
