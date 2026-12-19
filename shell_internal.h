#ifndef SHELL_INTERNAL_H_
#define SHELL_INTERNAL_H_

#include "shell.h"

/* 只在 shell_input 所在的唯一消费上下文调用，整批日志只恢复一次输入行。 */
uint8_t shell_log_begin(shell_t* sh);
void    shell_log_end(shell_t* sh, char last);

#endif /* SHELL_INTERNAL_H_ */
