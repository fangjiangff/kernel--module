#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>

#define SYSFS_PATH "/sys/kernel/prefetcher/pf_dis"

int main(int argc, char *argv[]) {
    if (argc != 2) {
        printf("用法: %s <0|1>\n", argv[0]);
        printf("  0 : 开启预取器 (PF_DIS=0)\n");
        printf("  1 : 关闭预取器 (PF_DIS=1)\n");
        return 1;
    }

    char *cmd = argv[1];
    if (strcmp(cmd, "0") != 0 && strcmp(cmd, "1") != 0) {
        printf("错误: 参数必须是 0 或 1。\n");
        return 1;
    }

    // 打开内核提供的接口
    int fd = open(SYSFS_PATH, O_RDWR);
    if (fd < 0) {
        perror("打开内核接口失败 (请检查内核模块是否已加载)");
        return 1;
    }

    // 写入控制指令
    if (write(fd, cmd, 1) < 0) {
        perror("写入内核接口失败");
        close(fd);
        return 1;
    }

    // 验证读取当前状态
    char current_state[2] = {0};
    lseek(fd, 0, SEEK_SET); // 将文件指针重置到开头
    if (read(fd, current_state, 1) > 0) {
        printf("成功! 当前预取器状态 (PF_DIS) 为: %s\n", current_state);
    }

    close(fd);
    return 0;
}