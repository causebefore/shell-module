# Shell

面向固件开发和现场调试的嵌入式控制台。支持变量读写、命令和参数补全、透传及中断日志。

## 特性

- 命令注册与执行 (支持宏导出)
- 参数解析 (空格分隔)
- 历史记录 (上下箭头)
- Tab 补全 (命令名/参数)
- 变量读写 (int/uint/float/bool/string)
- 用户认证与权限控制
- 透传模式
- ANSI 颜色输出
- ISR 安全日志队列
- 环形接收缓冲区 (中断安全)

## 移植说明

### 最小移植

推荐通过 `shell_port_backend_t` 接入底层传输，shell 核心只负责命令解析：

```c
static void console_write(void* ctx, const char* data, uint16_t len)
{
    (void) ctx;
    for (uint16_t i = 0; i < len; i++)
    {
        /* 实际项目应加入超时，避免外设异常时死等 */
        while (!(USART1->SR & USART_SR_TXE));
        USART1->DR = data[i];
    }
}

static int console_start(void* ctx)
{
    (void) ctx;
    USART1->CR1 |= USART_CR1_RXNEIE;
    return 0;
}

static const shell_port_backend_t backend = {
    .ctx = NULL,
    .write = console_write,
    .critical_enter = NULL,
    .critical_exit = NULL,
    .start = console_start,
};

shell_port_init(&backend);
```

### 主循环集成

```c
while (1) { shell_port_task(); }
```

中断接收模式下，在 ISR 中调用：

```c
void USART1_IRQHandler(void)
{
    if (USART1->SR & USART_SR_RXNE)
    {
        uint8_t ch = USART1->DR;
        shell_port_rx_from_isr(ch);
    }
}
```

也可通过 `read` 回调实现轮询接收（参见示例）。

### 移植示例

以下示例各自提供独立的初始化和任务入口。选择其中一个时，不要同时编译通用的 `shell_port.c`。

| 示例                                   | 环境               |
| -------------------------------------- | ------------------ |
| `examples/stm32_hal/`                  | STM32 HAL 库       |
| `examples/stm32_stdperiph/`            | STM32 标准外设库   |

## 新功能说明

### ISR 安全日志队列

在中断中安全输出日志，由主循环 drain 输出：

```c
// 中断中调用
shell_log_text_isr(&sh, "ISR event!\r\n");

// 主循环中 shell_task 会自动调用 shell_log_drain
// 也可手动调用
shell_log_drain(&sh);
```

配置 (`shell_cfg.h`):
- `SHELL_USING_LOG_QUEUE`: 启用/禁用 (默认 1)
- `SHELL_LOG_QUEUE_SIZE`: 队列大小，必须是 2 的幂 (默认 1024)

队列消费、`shell_input` 和透传切换应在同一个任务/主循环中执行。
普通交互按整批日志清行、输出、恢复提示符及光标，不会在 128 字节分块间插入提示符。
透传采用丢弃策略：不输出、不延迟重放日志，进入透传时也会清空原有队列。

### ANSI 颜色输出

```c
#include "shell_ansi.h"

// 带颜色输出
shell_print_color(&sh, ANSI_COLOR_RED, "Error!\r\n");
shell_printf_color(&sh, ANSI_COLOR_GREEN, "Value: %d\r\n", 42);
```

### 密码验证回调

输入 `login <用户名> <密码>` 时，终端会显示命令名和用户名，从密码首字符开始用 `*` 代替实际输入。编辑、同步日志和中断日志重绘都保留遮挡。验证回调仍接收原始密码。

密码非空时，光标只能在密码区移动。要修改用户名，先删光密码或按 Ctrl+C 重新输入。串口工具请关闭本地回显，避免它自行显示键入的字符。

通用端口初始化后，用 `shell_port_get_shell()` 取得实例。登录需要同时设置用户表和 `password_verify` 回调。

```c
static int my_verify(const shell_user_t* user, const char* pwd)
{
    // 自定义验证逻辑
    return check_password(user->name, pwd) ? 0 : -1;
}

static const shell_user_t users[] = {{"operator", SHELL_PERM_USER}};
// 在 shell_port_init 成功后调用
shell_t* sh = shell_port_get_shell();
shell_set_users(sh, users, sizeof(users) / sizeof(users[0]));
shell_set_password_verify(sh, my_verify);

// 如需停用登录，可调用 shell_set_password_verify(sh, NULL)。
```

## 配置选项

所有配置在 `shell_cfg.h` 中；带 `#ifndef` 保护的功能开关可通过编译器 `-D` 覆盖：

| 宏                      | 说明              | 默认值 |
| ----------------------- | ----------------- | ------ |
| `SHELL_CMD_SIZE`        | 命令缓冲区大小    | 128    |
| `SHELL_ARG_MAX`         | 最大参数数量      | 16     |
| `SHELL_RX_BUF_SIZE`    | 接收环形缓冲区    | 64     |
| `SHELL_USING_HISTORY`  | 历史记录          | 1      |
| `SHELL_USING_COMPLETION`| Tab 补全         | 1      |
| `SHELL_USING_VAR`      | 变量读写          | 1      |
| `SHELL_USING_AUTH`     | 用户认证          | 1      |
| `SHELL_USING_PASSTHROUGH`| 透传模式        | 1      |
| `SHELL_USING_LOG_QUEUE`| ISR 日志队列      | 1      |

## 命令导出

在任意 `.c` 文件中注册命令：

```c
static int cmd_hello(int argc, char* argv[])
{
    shell_printf(g_shell, "Hello, %s!\r\n", argc > 1 ? argv[1] : "World");
    return 0;
}
SHELL_EXPORT_CMD(hello, "Say hello", cmd_hello, SHELL_PERM_NONE);
```

Keil 工程需要链接脚本提供 `SHELL_CMD` / `SHELL_VAR` execution region。

关闭 `SHELL_USING_COMPLETION` 后，`SHELL_EXPORT_CMD_LIST` 仍然注册命令并保留权限设置，忽略补全列表。

## 终端输入

- 行尾追加只回显新字符。行中插入和 Delete（`ESC [ 3 ~`）会重绘并恢复光标。Esc 后直接输入普通字符会保留该字符。
- 默认最多输入 127 个可打印字符，最多 16 个参数（含命令名）。超出任一上限时拒绝执行。行过长时按回车或 Ctrl+C 重新输入。
- 内置接收队列的 64 字节全部可用。满后 ISR 只累计丢失字节数，`shell_task` 报告 `RX overflow`，清理积压数据并等待回车或 Ctrl+C。直接调用 `shell_rx_read` 的应用可检查 `rx_dropped_total`。
- 通过命令进入透传时，CRLF 只提交一次，配对的 LF 不交给透传回调。透传期间不打印提示符和溢出信息。Ctrl+] 退出后再报告接收丢失。
- 不需要变量调试时，可以设置 `SHELL_USING_VAR=0`，避免引入 `strtof` 等数值转换代码。使用 newlib-nano 并需要打印浮点变量时，应在链接选项中启用 `-u _printf_float`。

## 运行测试

```bash
cd test
make unity      # 首次运行需下载 Unity 框架
make            # 运行主测试
make test_all   # 运行所有测试
```

## 输入边界与回归测试

登录历史按照命令解析器的空格/制表符规则识别 `login`，只记录 `login ***`。
整数按目标类型转换，支持含 `e/E` 的十六进制数；溢出、尾部垃圾以及无符号负数均拒绝写入。
浮点数支持科学计数法，拒绝范围错误和 NaN/Infinity，失败时保留原变量值。

在 `test/` 下运行 `make test_all`，覆盖主功能、日志队列、ANSI、认证和端口适配器，并检查权限与补全开关的四种命令注册组合。
可通过 `UNITY_DIR=/path/to/Unity` 指定已有 Unity，通过相对路径 `BUILD_DIR=../../build-shell-tests` 指定测试产物位置。
主测试会随直接包含的 Shell 源文件变化重新编译。
