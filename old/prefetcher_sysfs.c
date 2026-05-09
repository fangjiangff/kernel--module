#include <linux/module.h>
#include <linux/kobject.h>
#include <linux/string.h>
#include <linux/sysfs.h>
#include <linux/init.h>

static struct kobject *prefetcher_kobj;

// 读取函数：当用户侧读取 sysfs 节点时调用
static ssize_t pf_dis_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf) {
    uint64_t val;
    // 读取 S3_0_c15_c1_4 (CPUECTLR_EL1)
    asm volatile("mrs %0, S3_0_c15_c1_4" : "=r" (val));
    // 提取第 15 位
    int is_disabled = (val >> 15) & 1;
    return sprintf(buf, "%d\n", is_disabled);
}

// 写入函数：当用户侧写入 sysfs 节点时调用
static ssize_t pf_dis_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count) {
    int disable_pf;
    uint64_t val;

    // 解析用户输入的数字 (0 或 1)
    if (kstrtoint(buf, 10, &disable_pf) < 0) return -EINVAL;

    asm volatile("mrs %0, S3_0_c15_c1_4" : "=r" (val));

    if (disable_pf == 1) {
        val |= (1ULL << 15);  // 设置第 15 位 (关闭预取器)
    } else if (disable_pf == 0) {
        val &= ~(1ULL << 15); // 清除第 15 位 (开启预取器)
    } else {
        return -EINVAL;
    }

    // 写回寄存器并执行指令同步屏障
    asm volatile("msr S3_0_c15_c1_4, %0" : : "r" (val));
    asm volatile("isb" : : : "memory");

    return count;
}

// 定义 sysfs 属性 (读写权限 0666，方便所有用户测试)
// static struct kobj_attribute pf_dis_attribute = __ATTR(pf_dis, 0666, pf_dis_show, pf_dis_store);
static struct kobj_attribute pf_dis_attribute = __ATTR(pf_dis, 0644, pf_dis_show, pf_dis_store);

static int __init prefetcher_init(void) {
    int error = 0;
    // 在 /sys/kernel/ 下创建 prefetcher 目录
    prefetcher_kobj = kobject_create_and_add("prefetcher", kernel_kobj);
    if (!prefetcher_kobj) return -ENOMEM;

    // 创建 pf_dis 文件
    error = sysfs_create_file(prefetcher_kobj, &pf_dis_attribute.attr);
    if (error) kobject_put(prefetcher_kobj);

    printk(KERN_INFO "Prefetcher sysfs interface created at /sys/kernel/prefetcher/pf_dis\n");
    return error;
}

static void __exit prefetcher_exit(void) {
    kobject_put(prefetcher_kobj);
    printk(KERN_INFO "Prefetcher sysfs interface removed.\n");
}

module_init(prefetcher_init);
module_exit(prefetcher_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Your Name");
MODULE_DESCRIPTION("Sysfs interface for CPUECTLR_EL1 PF_DIS control");