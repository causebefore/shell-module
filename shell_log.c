/**
 *
 * @file shell_log.c
 * @author liu (lbq08@foxmail.com)
 * @brief ISR日志队列 - 中断安全的日志缓冲
 *
 * @copyright Copyright (c) 2026 liu
 * For study and research only
 */
#include "shell.h"
#include "shell_internal.h"

#include <inttypes.h>
#include <stdio.h>
#include <string.h>

#if SHELL_USING_LOG_QUEUE

    #define STR_LOG_DROPPED "[log dropped %" PRIu32 " bytes]\r\n"

    /* 编译时校验: SHELL_LOG_QUEUE_SIZE 必须是2的幂 */
    #if (SHELL_LOG_QUEUE_SIZE & (SHELL_LOG_QUEUE_SIZE - 1)) != 0
        #error "SHELL_LOG_QUEUE_SIZE must be a power of 2"
    #endif

static uint32_t shell_log_lock(shell_t* sh)
{
    if (sh && sh->critical_enter && sh->critical_exit)
    {
        return sh->critical_enter();
    }
    return 0u;
}

static void shell_log_unlock(shell_t* sh, uint32_t state)
{
    if (sh && sh->critical_enter && sh->critical_exit)
    {
        sh->critical_exit(state);
    }
}

static uint16_t shell_strnlen_isr(const char* s, uint16_t max_len)
{
    uint16_t len = 0;
    while (len < max_len && s[len] != '\0')
    {
        len++;
    }
    return len;
}

/**
 * @brief 向日志队列写入原始数据 (ISR安全)
 * @param sh   shell实例
 * @param data 数据指针
 * @param len  数据长度
 * @return 实际写入的字节数
 */
int shell_log_isr(shell_t* sh, const uint8_t* data, uint16_t len)
{
    if (!sh || !data || len == 0)
    {
        return 0;
    }

    uint16_t written    = 0;
    uint32_t lock_state = shell_log_lock(sh);
    #if SHELL_USING_PASSTHROUGH
    if (sh->is_passthrough)
    {
        shell_log_unlock(sh, lock_state);
        return 0; /* 透传明确采用抑制策略，不将日志混入协议或延后显示。 */
    }
    #endif
    uint16_t head = sh->log_head;

    for (uint16_t i = 0; i < len; i++)
    {
        uint16_t next = (head + 1) & (SHELL_LOG_QUEUE_SIZE - 1);
        if (next == sh->log_tail)
        {
            /* 队列满，记录丢弃 */
            sh->log_dropped_total += (len - written);
            break;
        }
        sh->log_buf[head] = data[i];
        head              = next;
        written++;
    }

    __asm volatile("" ::: "memory"); /* 确保数据写入先于 head 更新 */
    sh->log_head = head;
    shell_log_unlock(sh, lock_state);
    return (int) written;
}

/**
 * @brief 向日志队列写入文本 (ISR安全)
 * @param sh shell实例
 * @param s  以null结尾的字符串
 * @return 实际写入的字节数 (不含null终止符)
 */
int shell_log_text_isr(shell_t* sh, const char* s)
{
    if (!sh || !s)
    {
        return 0;
    }

    uint16_t len = shell_strnlen_isr(s, SHELL_LOG_QUEUE_SIZE - 1);
    return shell_log_isr(sh, (const uint8_t*) s, len);
}

/**
 * @brief 从日志队列取出数据并输出 (主循环调用)
 * @param sh shell实例
 */
void shell_log_drain(shell_t* sh)
{
    if (!sh || !sh->write)
    {
        return;
    }

    uint32_t lock_state = shell_log_lock(sh);
    uint16_t tail       = sh->log_tail;
    uint16_t head       = sh->log_head;
    #if SHELL_USING_PASSTHROUGH
    if (sh->is_passthrough)
    {
        sh->log_tail             = head;
        sh->log_dropped_reported = sh->log_dropped_total;
        shell_log_unlock(sh, lock_state);
        return;
    }
    #endif
    uint32_t dropped         = sh->log_dropped_total - sh->log_dropped_reported;
    sh->log_dropped_reported = sh->log_dropped_total;
    __asm volatile("" ::: "memory"); /* 确保先读取 head 再访问数据 */
    shell_log_unlock(sh, lock_state);

    if (tail == head)
    {
        /* 队列为空 */
        return;
    }

    uint8_t begun = 0;
    char    last  = '\n';

    /*
     * 输出丢弃报告 (如果有)
     * 只在有新丢弃时报告，避免重复输出
     */
    while (tail != head)
    {
        uint8_t  temp[SHELL_LOG_DRAIN_CHUNK_SIZE];
        uint16_t chunk = (head > tail) ? (head - tail) : (SHELL_LOG_QUEUE_SIZE - tail);
        if (chunk > SHELL_LOG_DRAIN_CHUNK_SIZE)
        {
            chunk = SHELL_LOG_DRAIN_CHUNK_SIZE;
        }

        lock_state = shell_log_lock(sh);
        memcpy(temp, (const void*) &sh->log_buf[tail], chunk);
        tail = (tail + chunk) & (SHELL_LOG_QUEUE_SIZE - 1);
        __asm volatile("" ::: "memory"); /* 确保复制完成后再释放队列空间 */
        sh->log_tail = tail;
        shell_log_unlock(sh, lock_state);

        if (!begun)
        {
            if (!shell_log_begin(sh))
            {
                return;
            }
            begun = 1;
            if (dropped != 0U)
            {
                char    drop_msg[48];
                int32_t n = snprintf(drop_msg, sizeof(drop_msg), STR_LOG_DROPPED, dropped);
                if (n > 0)
                {
                    if ((size_t) n >= sizeof(drop_msg))
                    {
                        n = sizeof(drop_msg) - 1;
                    }
                    sh->write(drop_msg, (uint16_t) n);
                }
            }
        }
        sh->write((const char*) temp, chunk);
        last = (char) temp[chunk - 1U];
    }
    shell_log_end(sh, last);
}

#endif /* SHELL_USING_LOG_QUEUE */
