/**
 *
 * @file shell.h
 * @author liu (lbq08@foxmail.com)
 * @brief 嵌入式调试控制台接口
 *
 * @copyright Copyright (c) 2026 liu
 * For study and research only
 */
#ifndef SHELL_H_
#define SHELL_H_

#include "shell_cfg.h"

#include <stddef.h>
#include <stdint.h>

/* 命令结构体 */
typedef struct
{
    const char* name;
    const char* desc;
    int (*func)(int argc, char* argv[]);
#if SHELL_USING_AUTH
    uint8_t permission; /* 权限掩码: 0=无限制, 其他=需要对应权限 */
#endif
#if SHELL_USING_COMPLETION
    const char** comp_list; /* 参数补全列表 (NULL结尾), 可为NULL */
#endif
} shell_cmd_t;

/* ==================== 变量导出 ==================== */
#if SHELL_USING_VAR

/* 变量类型 */
typedef enum
{
    SHELL_VAR_INT,    /* int 型 */
    SHELL_VAR_UINT,   /* unsigned int 型 */
    SHELL_VAR_FLOAT,  /* float 型 */
    SHELL_VAR_BOOL,   /* bool 型 (0/1) */
    SHELL_VAR_STRING, /* 字符串 (只读) */
} shell_var_type_t;

/* 变量结构体 */
typedef struct
{
    const char*      name;        /* 变量名 */
    void*            ptr;         /* 变量指针 */
    shell_var_type_t type;        /* 变量类型 */
    uint8_t          is_readonly; /* 只读标志 */
} shell_var_t;

#endif /* SHELL_USING_VAR */

#if SHELL_USING_AUTH
/* 用户结构体 */
typedef struct
{
    const char* name;       /* 用户名 */
    uint8_t     permission; /* 权限掩码 */
} shell_user_t;

    /* 权限等级定义 */
    #define SHELL_PERM_NONE  0x00 /* 无限制 */
    #define SHELL_PERM_USER  0x01 /* 普通用户 */
    #define SHELL_PERM_ADMIN 0x02 /* 管理员 */
    #define SHELL_PERM_ROOT  0xFF /* 超级用户 */

/* 密码验证回调类型 */
typedef int (*shell_password_verify_fn_t)(const shell_user_t* user, const char* input_password);
#endif

typedef uint32_t (*shell_critical_enter_fn_t)(void);
typedef void (*shell_critical_exit_fn_t)(uint32_t state);

/* Shell配置结构体 */
typedef struct
{
    void (*write)(const char* data, uint16_t len); /* 必须实现 */
    shell_critical_enter_fn_t critical_enter;      /* 可选: 进入临界区 */
    shell_critical_exit_fn_t  critical_exit;       /* 可选: 退出临界区 */
#if SHELL_USING_AUTH
    shell_password_verify_fn_t password_verify; /* 可选，未设置时登录失败 */
#endif
    /* 可扩展：未来可添加其他配置项 */
} shell_config_t;

/* ==================== 命令导出宏 ==================== */
/*
 * 使用方法：在任意 .c 文件中添加命令：
 *   SHELL_EXPORT_CMD(test, "Test command", cmd_test, SHELL_PERM_NONE);
 *
 * 链接脚本需要添加：
 *   .shell_cmd :
 *   {
 *       . = ALIGN(4);
 *       __shell_cmd_start = .;
 *       KEEP(*(.shell_cmd*))
 *       __shell_cmd_end = .;
 *   } > FLASH
 */

/* Keil/ARMCC 编译器 */
#if defined(__CC_ARM) || defined(__ARMCC_VERSION)
    #define SHELL_USED    __attribute__((used))
    #define SHELL_SECTION __attribute__((section("SHELL_CMD")))
/* GCC 编译器 */
#elif defined(__GNUC__)
    #define SHELL_USED    __attribute__((used))
    #define SHELL_SECTION __attribute__((section(".shell_cmd")))
/* IAR 编译器 */
#elif defined(__ICCARM__)
    #define SHELL_USED
    #define SHELL_SECTION @ ".shell_cmd"
#else
    #define SHELL_USED
    #define SHELL_SECTION
#endif

/**
 * @brief 命令导出宏
 * @param _name 命令名称（不加引号）
 * @param _desc 命令描述（字符串）
 * @param _func 命令函数（int func(int argc, char* argv[])）
 * @param _perm 权限掩码（仅 SHELL_USING_AUTH 启用时有效）
 */
#if SHELL_USING_AUTH && SHELL_USING_COMPLETION
    /* 带权限和补全列表 */
    #define SHELL_EXPORT_CMD(_name, _desc, _func, _perm)                                                               \
        SHELL_USED const shell_cmd_t __shell_cmd_##_name SHELL_SECTION = {                                             \
            .name       = #_name,                                                                                      \
            .desc       = _desc,                                                                                       \
            .func       = _func,                                                                                       \
            .permission = _perm,                                                                                       \
            .comp_list  = NULL,                                                                                        \
        }
    #define SHELL_EXPORT_CMD_LIST(_name, _desc, _func, _perm, _list)                                                   \
        SHELL_USED const shell_cmd_t __shell_cmd_##_name SHELL_SECTION = {                                             \
            .name       = #_name,                                                                                      \
            .desc       = _desc,                                                                                       \
            .func       = _func,                                                                                       \
            .permission = _perm,                                                                                       \
            .comp_list  = _list,                                                                                       \
        }
#elif SHELL_USING_AUTH
    #define SHELL_EXPORT_CMD(_name, _desc, _func, _perm)                                                               \
        SHELL_USED const shell_cmd_t __shell_cmd_##_name SHELL_SECTION = {                                             \
            .name       = #_name,                                                                                      \
            .desc       = _desc,                                                                                       \
            .func       = _func,                                                                                       \
            .permission = _perm,                                                                                       \
        }
#elif SHELL_USING_COMPLETION
    #define SHELL_EXPORT_CMD(_name, _desc, _func, ...)                                                                 \
        SHELL_USED const shell_cmd_t __shell_cmd_##_name SHELL_SECTION = {                                             \
            .name      = #_name,                                                                                       \
            .desc      = _desc,                                                                                        \
            .func      = _func,                                                                                        \
            .comp_list = NULL,                                                                                         \
        }
    #define SHELL_EXPORT_CMD_LIST(_name, _desc, _func, _perm, _list)                                                   \
        SHELL_USED const shell_cmd_t __shell_cmd_##_name SHELL_SECTION = {                                             \
            .name      = #_name,                                                                                       \
            .desc      = _desc,                                                                                        \
            .func      = _func,                                                                                        \
            .comp_list = _list,                                                                                        \
        }
#else
    #define SHELL_EXPORT_CMD(_name, _desc, _func, ...)                                                                 \
        SHELL_USED const shell_cmd_t __shell_cmd_##_name SHELL_SECTION = {                                             \
            .name = #_name,                                                                                            \
            .desc = _desc,                                                                                             \
            .func = _func,                                                                                             \
        }
#endif

#if !SHELL_USING_COMPLETION
    /* 关闭补全时只忽略候选列表，命令及其权限照常注册。 */
    #define SHELL_EXPORT_CMD_LIST(_name, _desc, _func, _perm, _list) SHELL_EXPORT_CMD(_name, _desc, _func, _perm)
#endif

/* ==================== 变量导出宏 ==================== */
#if SHELL_USING_VAR

    /* Keil/ARMCC 编译器 */
    #if defined(__CC_ARM) || defined(__ARMCC_VERSION)
        #define SHELL_VAR_SECTION __attribute__((section("SHELL_VAR")))
    #elif defined(__GNUC__)
        #define SHELL_VAR_SECTION __attribute__((section(".shell_var")))
    #elif defined(__ICCARM__)
        #define SHELL_VAR_SECTION @ ".shell_var"
    #else
        #define SHELL_VAR_SECTION
    #endif

    /**
     * @brief 导出变量宏
     * @param _name 变量名（不加引号）
     * @param _ptr  变量指针
     * @param _type 变量类型 (SHELL_VAR_INT/UINT/FLOAT/BOOL/STRING)
     */
    #define SHELL_EXPORT_VAR(_name, _ptr, _type)                                                                       \
        SHELL_USED const shell_var_t __shell_var_##_name SHELL_VAR_SECTION = {                                         \
            .name        = #_name,                                                                                     \
            .ptr         = (void*) (_ptr),                                                                             \
            .type        = _type,                                                                                      \
            .is_readonly = 0,                                                                                          \
        }

    /**
     * @brief 导出只读变量宏
     */
    #define SHELL_EXPORT_VAR_RO(_name, _ptr, _type)                                                                    \
        SHELL_USED const shell_var_t __shell_var_##_name SHELL_VAR_SECTION = {                                         \
            .name        = #_name,                                                                                     \
            .ptr         = (void*) (_ptr),                                                                             \
            .type        = _type,                                                                                      \
            .is_readonly = 1,                                                                                          \
        }

    /* 变量段符号 */
    #if defined(__CC_ARM) || defined(__ARMCC_VERSION)
extern const shell_var_t Image$$SHELL_VAR$$Base[];
extern const shell_var_t Image$$SHELL_VAR$$Limit[];
        #define __shell_var_start Image$$SHELL_VAR$$Base
        #define __shell_var_end   Image$$SHELL_VAR$$Limit
    #elif defined(__ICCARM__)
        #pragma section = ".shell_var"
        #define __shell_var_start ((const shell_var_t*) __section_begin(".shell_var"))
        #define __shell_var_end   ((const shell_var_t*) __section_end(".shell_var"))
    #else
extern const shell_var_t __shell_var_start[];
extern const shell_var_t __shell_var_end[];
    #endif

    #define SHELL_VAR_LIST() (__shell_var_start)
    /* 段边界由链接器提供，用字节地址计算条目数。 */
    #define SHELL_VAR_COUNT()                                                                                          \
        ((uint16_t) (((uintptr_t) __shell_var_end - (uintptr_t) __shell_var_start) / sizeof(shell_var_t)))

#endif /* SHELL_USING_VAR */

/*
 * 宏导出功能说明：
 * Keil scatter 文件需要添加 SHELL_CMD 区域
 * 使用 SHELL_EXPORT_CMD 宏在任意 .c 文件中注册命令
 */
#if SHELL_USING_CMD_EXPORT
    #if defined(__CC_ARM) || defined(__ARMCC_VERSION)
/* Keil/ARMCC: 使用链接器区域符号 (SHELL_CMD 是 scatter 文件中的执行区域名) */
extern const shell_cmd_t Image$$SHELL_CMD$$Base[];
extern const shell_cmd_t Image$$SHELL_CMD$$Limit[];
        #define __shell_cmd_start Image$$SHELL_CMD$$Base
        #define __shell_cmd_end   Image$$SHELL_CMD$$Limit
    #elif defined(__ICCARM__)
        /* IAR: 使用段属性 */
        #pragma section = ".shell_cmd"
        #define __shell_cmd_start ((const shell_cmd_t*) __section_begin(".shell_cmd"))
        #define __shell_cmd_end   ((const shell_cmd_t*) __section_end(".shell_cmd"))
    #else
/* GCC: 使用标准段符号 */
extern const shell_cmd_t __shell_cmd_start[];
extern const shell_cmd_t __shell_cmd_end[];
    #endif

    /* 获取导出命令列表 */
    #define SHELL_CMD_LIST() (__shell_cmd_start)
    #define SHELL_CMD_COUNT()                                                                                          \
        ((uint16_t) (((uintptr_t) __shell_cmd_end - (uintptr_t) __shell_cmd_start) / sizeof(shell_cmd_t)))
#endif /* SHELL_USING_CMD_EXPORT */

/* Shell控制块 */
typedef struct
{
    char     cmd_buf[SHELL_CMD_SIZE];
    uint16_t cmd_len;
    uint16_t cmd_pos;

#if SHELL_USING_HISTORY
    char    hist[SHELL_HISTORY_MAX][SHELL_CMD_SIZE];
    uint8_t hist_cnt;
    uint8_t hist_idx;
    uint8_t hist_cur;
#endif

#if SHELL_RX_BUF_SIZE > 0
    /* 读写计数器自然回绕，仅访问数组时取模。 */
    volatile uint8_t  rx_buf[SHELL_RX_BUF_SIZE];
    volatile uint16_t rx_head;          /* 写入位置 (中断写) */
    volatile uint16_t rx_tail;          /* 读取位置 (主循环读) */
    volatile uint32_t rx_dropped_total; /* ISR 累计丢字节数 */
    uint32_t          rx_dropped_reported;
#endif

#if SHELL_USING_LOG_QUEUE
    /* ISR日志队列 */
    uint8_t           log_buf[SHELL_LOG_QUEUE_SIZE];
    volatile uint16_t log_head;              // ISR写
    volatile uint16_t log_tail;              // 主循环读
    volatile uint32_t log_dropped_total;     // 丢弃计数
    uint32_t          log_dropped_reported;  // 已报告的丢弃计数
#endif

    const shell_cmd_t* cmds;
    uint16_t           cmd_cnt;

    uint8_t esc_state;
    uint8_t esc_buf[4];
    uint8_t esc_idx;
    uint8_t discard_line; /* 丢弃残缺命令直到回车或 Ctrl+C */
    uint8_t last_was_cr;  /* 上一个字符是 CR，用于跳过 \r\n 中的 \n */
    uint8_t is_active;    /* 命令执行中标志，用于尾行模式优化 */
    uint8_t is_inited;    /* 首次任务初始化标志 */

#if SHELL_USING_PASSTHROUGH
    volatile uint8_t is_passthrough; /* 主循环切换，日志 ISR 读取 */
    void (*pt_handler)(uint8_t ch);
#endif

#if SHELL_USING_AUTH
    const shell_user_t*        users;           /* 用户列表 */
    uint8_t                    user_cnt;        /* 用户数量 */
    const shell_user_t*        cur_user;        /* 当前用户 */
    uint8_t                    is_checked;      /* 密码已校验 */
    shell_password_verify_fn_t password_verify; /* 自定义密码验证回调 (可选) */
#endif

    void (*write)(const char* data, uint16_t len);
    int (*read)(char* data, uint16_t len);
    shell_critical_enter_fn_t critical_enter;
    shell_critical_exit_fn_t  critical_exit;
} shell_t;

/* 全局shell指针 */
extern shell_t* g_shell;

/* API */
void shell_init(shell_t* sh, const shell_config_t* cfg);
void shell_task(shell_t* sh);
void shell_input(shell_t* sh, char ch);
void shell_print(shell_t* sh, const char* str);
void shell_printf(shell_t* sh, const char* fmt, ...);
void shell_log(const char* buf, int len);

/* ANSI增强API */
void shell_print_color(shell_t* sh, const char* color, const char* str);
void shell_printf_color(shell_t* sh, const char* color, const char* fmt, ...);

/* 环形缓冲区API (中断安全) */
#if SHELL_RX_BUF_SIZE > 0
void shell_rx_push(shell_t* sh, uint8_t ch);                            /* 中断中调用: 写入单字节 */
void shell_rx_push_buf(shell_t* sh, const uint8_t* data, uint16_t len); /* 中断中调用: 写入多字节 */
int  shell_rx_read(shell_t* sh, char* buf, uint16_t max_len);           /* 主循环调用: 读取数据 */
#endif

#if SHELL_USING_LOG_QUEUE
/* ISR日志队列API */
/* 入队可来自任务/ISR；drain、输入处理及透传切换必须在同一消费上下文。
 * 透传期间丢弃日志；交互期间整批输出后恢复提示符、输入行和光标。 */
int  shell_log_isr(shell_t* sh, const uint8_t* data, uint16_t len);
int  shell_log_text_isr(shell_t* sh, const char* s);
void shell_log_drain(shell_t* sh);
#endif

#if SHELL_USING_PASSTHROUGH
void shell_set_passthrough(shell_t* sh, void (*handler)(uint8_t));
void shell_exit_passthrough(shell_t* sh);
#endif

/* 内置命令 */
int cmd_help(int argc, char* argv[]);
int cmd_clear(int argc, char* argv[]);
#if SHELL_USING_HISTORY
int cmd_history(int argc, char* argv[]);
#endif
#if SHELL_USING_VAR
int cmd_var(int argc, char* argv[]);
int cmd_vars(int argc, char* argv[]);
#endif

#if SHELL_USING_AUTH
/* 用户认证 API */
void shell_set_users(shell_t* sh, const shell_user_t* users, uint8_t cnt);
int  shell_login(shell_t* sh, const char* name, const char* password);
void shell_logout(shell_t* sh);
void shell_set_password_verify(shell_t* sh, shell_password_verify_fn_t verify);
int  cmd_login(int argc, char* argv[]);
int  cmd_logout(int argc, char* argv[]);
int  cmd_whoami(int argc, char* argv[]);
#endif

/* 使用导出命令初始化 (配合 SHELL_EXPORT_CMD 宏，需链接脚本支持) */
#if SHELL_USING_CMD_EXPORT
    #define shell_init_export(sh, w) shell_init(sh, &(shell_config_t) {.write = w})
#endif

#endif
