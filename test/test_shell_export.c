/* 只包含公共头文件，验证同一组命令在功能裁剪前后均可注册。 */
#include "../shell.h"

#if defined(__APPLE__)
    /* 主机使用 Mach-O，跳过 ELF 段名检查。 */
    #undef SHELL_SECTION
    #define SHELL_SECTION
#endif

SHELL_EXPORT_CMD(info, "Info", cmd_help, SHELL_PERM_NONE);

#if SHELL_USING_COMPLETION
static const char* s_modes[] = {"uart", "spi", NULL};
#endif
SHELL_EXPORT_CMD_LIST(mode, "Mode", cmd_clear, SHELL_PERM_ADMIN, s_modes);
