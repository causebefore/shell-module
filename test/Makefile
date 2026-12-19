# Shell模块 Unity 单元测试 Makefile
# 使用方法:
#   make          - 编译并运行主测试
#   make build    - 仅编译主测试
#   make run      - 运行主测试
#   make test_log  - 编译并运行ISR日志队列测试
#   make test_ansi - 编译并运行ANSI增强测试
#   make test_auth - 编译并运行密码验证回调测试
#   make test_port - 编译并运行端口适配器测试
#   make test_export - 检查不同功能开关下的命令注册
#   make test_all  - 运行所有测试
#   make clean    - 清理
#   make unity    - 下载Unity框架

CC      = gcc
UNITY_DIR ?= unity
BUILD_DIR ?= .
CFLAGS  = -Wall -Wextra -Wno-unused-parameter -std=c99 -I. -I$(UNITY_DIR)/src -I..
# 实现直接包含进测试翻译单元，源码变化也必须触发重新编译。
SHELL_DEPS = $(wildcard ../*.c ../*.h) test_shell_mock.h $(UNITY_DIR)/src/unity.h

# 跨平台可执行文件后缀
ifeq ($(OS),Windows_NT)
    TARGET      = test_shell.exe
    TARGET_LOG  = test_shell_log.exe
    TARGET_ANSI = test_shell_ansi.exe
    TARGET_AUTH = test_shell_auth.exe
    TARGET_PORT = test_shell_port_adapter.exe
else
    TARGET      = test_shell
    TARGET_LOG  = test_shell_log
    TARGET_ANSI = test_shell_ansi
    TARGET_AUTH = test_shell_auth
    TARGET_PORT = test_shell_port_adapter
endif

TARGET      := $(BUILD_DIR)/$(TARGET)
TARGET_LOG  := $(BUILD_DIR)/$(TARGET_LOG)
TARGET_ANSI := $(BUILD_DIR)/$(TARGET_ANSI)
TARGET_AUTH := $(BUILD_DIR)/$(TARGET_AUTH)
TARGET_PORT := $(BUILD_DIR)/$(TARGET_PORT)

SRCS    = test_shell.c test_shell_mock.c $(UNITY_DIR)/src/unity.c

.PHONY: all build run clean unity test_log test_ansi test_auth test_port test_export test_all

all: build run

build: $(TARGET)

$(BUILD_DIR):
	mkdir -p $@

$(TARGET): $(SRCS) $(SHELL_DEPS) | $(BUILD_DIR)
	$(CC) $(CFLAGS) -o $@ $(SRCS)

run: $(TARGET)
	./$(TARGET)

# ISR日志队列测试
test_log: test_shell_log.c test_shell_mock.c $(UNITY_DIR)/src/unity.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -o $(TARGET_LOG) $^
	./$(TARGET_LOG)

# ANSI增强测试
test_ansi: test_shell_ansi.c test_shell_mock.c $(UNITY_DIR)/src/unity.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -o $(TARGET_ANSI) $^
	./$(TARGET_ANSI)

# 密码验证回调测试
test_auth: test_shell_auth.c test_shell_mock.c $(UNITY_DIR)/src/unity.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -o $(TARGET_AUTH) $^
	./$(TARGET_AUTH)

# 端口适配器测试
test_port: test_shell_port_adapter.c test_shell_mock.c $(UNITY_DIR)/src/unity.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -o $(TARGET_PORT) $^
	./$(TARGET_PORT)

# 公共头文件及命令导出宏编译检查
test_export: test_shell_export.c
	$(CC) $(CFLAGS) -fsyntax-only $<
	$(CC) $(CFLAGS) -DSHELL_USING_AUTH=0 -fsyntax-only $<
	$(CC) $(CFLAGS) -DSHELL_USING_COMPLETION=0 -fsyntax-only $<
	$(CC) $(CFLAGS) -DSHELL_USING_COMPLETION=0 -DSHELL_USING_AUTH=0 -fsyntax-only $<

# 运行所有测试
test_all: all test_log test_ansi test_auth test_port test_export

clean:
	rm -f $(TARGET) $(TARGET_LOG) $(TARGET_ANSI) $(TARGET_AUTH) $(TARGET_PORT) *.o

# 下载 Unity 测试框架
unity:
	@if [ ! -d "unity" ]; then \
		echo "Downloading Unity..."; \
		git clone --depth 1 https://github.com/ThrowTheSwitch/Unity.git unity; \
	else \
		echo "Unity already exists."; \
	fi
