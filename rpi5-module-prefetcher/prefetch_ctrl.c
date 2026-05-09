#include <linux/module.h>
#include <linux/kernel.h>

/* * Cortex-A76 CPUECTLR_EL1 寄存器定义
 * 根据 ARM 相关文档，CPUECTLR_EL1 是一个 64 位寄存器
 * PF_DIS 位位于 bit [15]
 */
#define CPUECTLR_EL1_PF_DIS (1ULL << 15)
#define PF_STI_DIS (1ULL << 8) // Disables store prefetches at issue (not overridden by CPUECTLR_EL1[15]). 
#define PF_STS_DIS (1ULL << 7) // Disables store-stride prefetches. 
#define RPF_DIS (1ULL << 5) // Disables read prefetches.
#define MM_TLBPF_DIS (1ULL << 51)
/**
 * 禁用预取器 (Disable Prefetcher)
 * 设置 CPUECTLR_EL1 的第 15 位
 */
void disable_all_prefetcher(void *info) {
    u64 value;

    // 读取当前 CPUECTLR_EL1 的值
    // 注意：S3_0_C15_C1_4 是 CPUECTLR_EL1 的系统寄存器编码
    // https://github.com/ARM-software/arm-trusted-firmware/blob/master/include/lib/cpus/aarch64/cortex_a76.h
    asm volatile("mrs %0, s3_0_c15_c1_4" : "=r" (value));

    pr_info("CPU[%d] Current CPUECTLR_EL1: 0x%llx\n", smp_processor_id(), value);
    // 设置 PF_DIS 位 。CPUECTLR_EL1_PF_DIS = 1 ：Disables hardware prefetching.
    value |= CPUECTLR_EL1_PF_DIS;
    
    // 写回寄存器
    asm volatile("msr s3_0_c15_c1_4, %0" : : "r" (value));
    
    // 内存屏障，确保指令执行序列
    isb();
    
    pr_info("CPU[%d] Prefetcher Disabled (CPUECTLR_EL1: 0x%llx)\n", smp_processor_id(), value);
}

void disable_store_stride_prefetcher(void *info) {
    u64 value;

    // 读取当前 CPUECTLR_EL1 的值
    asm volatile("mrs %0, s3_0_c15_c1_4" : "=r" (value));

    pr_info("CPU[%d] Current CPUECTLR_EL1: 0x%llx\n", smp_processor_id(), value);
    // 设置 PF_STI_DIS 位 。CPUECTLR_EL1_PF_STI_DIS = 1 ：Disables store-stride prefetches.
    value |= PF_STI_DIS;
    value |= PF_STS_DIS;
    
    // 写回寄存器
    asm volatile("msr s3_0_c15_c1_4, %0" : : "r" (value));
    
    // 内存屏障，确保指令执行序列
    isb();
    
    pr_info("CPU[%d] Store-Stride Prefetcher Disabled (CPUECTLR_EL1: 0x%llx)\n", smp_processor_id(), value);
}

void enable_store_stride_prefetcher(void *info) {
    u64 value;

    // 读取当前 CPUECTLR_EL1 的值
    asm volatile("mrs %0, s3_0_c15_c1_4" : "=r" (value));

    pr_info("CPU[%d] Current CPUECTLR_EL1: 0x%llx\n", smp_processor_id(), value);
    // 清除 PF_STI_DIS 位 。CPUECTLR_EL1_PF_STI_DIS = 0 ：Enables store-stride prefetches. This is the reset value.
    value &= ~PF_STI_DIS;
    value &= ~PF_STS_DIS;
    // 写回寄存器
    asm volatile("msr s3_0_c15_c1_4, %0" : : "r" (value));
    
    // 内存屏障，确保指令执行序列
    isb();
    
    pr_info("CPU[%d] Store-Stride Prefetcher Enabled (CPUECTLR_EL1: 0x%llx)\n", smp_processor_id(), value);
}   

void disable_region_prefetcher(void *info) {
    u64 value;

    // 读取当前 CPUECTLR_EL1 的值
    asm volatile("mrs %0, s3_0_c15_c1_4" : "=r" (value));

    pr_info("CPU[%d] Current CPUECTLR_EL1: 0x%llx\n", smp_processor_id(), value);
    // 设置 RPF_DIS 位 。CPUECTLR_EL1_RPF_DIS = 1 ：Disables region prefetches.
    value |= RPF_DIS;
    
    // 写回寄存器
    asm volatile("msr s3_0_c15_c1_4, %0" : : "r" (value));
    
    // 内存屏障，确保指令执行序列
    isb();
    
    pr_info("CPU[%d] Region Prefetcher Disabled (CPUECTLR_EL1: 0x%llx)\n", smp_processor_id(), value);
}

void enable_region_prefetcher(void *info) {
    u64 value;

    // 读取当前 CPUECTLR_EL1 的值
    asm volatile("mrs %0, s3_0_c15_c1_4" : "=r" (value));

    pr_info("CPU[%d] Current CPUECTLR_EL1: 0x%llx\n", smp_processor_id(), value);
    // 清除 RPF_DIS 位 。CPUECTLR_EL1_RPF_DIS = 0 ：Enables read prefetches. This is the reset value.
    value &= ~RPF_DIS;
    
    // 写回寄存器
    asm volatile("msr s3_0_c15_c1_4, %0" : : "r" (value));
    
    // 内存屏障，确保指令执行序列
    isb();
    
    pr_info("CPU[%d] Region Prefetcher Enabled (CPUECTLR_EL1: 0x%llx)\n", smp_processor_id(), value);
}   
/**
 * 启用预取器 (Enable Prefetcher)
 * 清除 CPUECTLR_EL1 的第 15 位
 */

void disable_mmu_tlb_prefetcher(void *info) {
    u64 value;

    // 读取当前 CPUECTLR_EL1 的值
    asm volatile("mrs %0, s3_0_c15_c1_4" : "=r" (value));

    pr_info("CPU[%d] Current CPUECTLR_EL1: 0x%llx\n", smp_processor_id(), value);
    // 设置 MM_TLBPF_DIS 位 。CPUECTLR_EL1_MM_TLBPF_DIS = 1 ：Disables MMU TLB prefetches.
    value |= MM_TLBPF_DIS;
    
    // 写回寄存器
    asm volatile("msr s3_0_c15_c1_4, %0" : : "r" (value));
    
    // 内存屏障，确保指令执行序列
    isb();
    
    pr_info("CPU[%d] MMU TLB Prefetcher Disabled (CPUECTLR_EL1: 0x%llx)\n", smp_processor_id(), value);

}

void enable_mmu_tlb_prefetcher(void *info) {
    u64 value;

    // 读取当前 CPUECTLR_EL1 的值
    asm volatile("mrs %0, s3_0_c15_c1_4" : "=r" (value));

    pr_info("CPU[%d] Current CPUECTLR_EL1: 0x%llx\n", smp_processor_id(), value);
    // 清除 MM_TLBPF_DIS 位 。CPUECTLR_EL1_MM_TLBPF_DIS = 0 ：Enables MMU TLB prefetches. This is the reset value.
    value &= ~MM_TLBPF_DIS;
    
    // 写回寄存器
    asm volatile("msr s3_0_c15_c1_4, %0" : : "r" (value));
    
    // 内存屏障，确保指令执行序列
    isb();
    
    pr_info("CPU[%d] MMU TLB Prefetcher Enabled (CPUECTLR_EL1: 0x%llx)\n", smp_processor_id(), value);
}

void enable_all_prefetcher(void *info) {
    u64 value;

    // 读取当前 CPUECTLR_EL1 的值
    asm volatile("mrs %0, s3_0_c15_c1_4" : "=r" (value));
    
    // 清除 PF_DIS 位。。CPUECTLR_EL1_PF_DIS = 0 Enables hardware prefetching. This is the reset value.
    value &= ~CPUECTLR_EL1_PF_DIS;
    
    // 写回寄存器
    asm volatile("msr s3_0_c15_c1_4, %0" : : "r" (value));
    
    isb();

    pr_info("CPU[%d] Prefetcher Enabled (CPUECTLR_EL1: 0x%llx)\n", smp_processor_id(), value);
}

int init_module(void) {
    // 在所有核心上执行禁用操作（或根据需求改为启用）
    on_each_cpu(disable_store_stride_prefetcher, NULL, 1);
    on_each_cpu(disable_region_prefetcher, NULL, 1);
    // on_each_cpu(disable_mmu_tlb_prefetcher, NULL, 1);
    printk(KERN_INFO "Cortex-A76 store-stride and region prefetcher disabled on all cores\n");
    return 0;
}

void cleanup_module(void) {
    // 卸载模块时恢复预取器启用状态
    // on_each_cpu(enable_all_prefetcher, NULL, 1);
    on_each_cpu(enable_store_stride_prefetcher, NULL, 1);
    on_each_cpu(enable_region_prefetcher, NULL, 1);
    // on_each_cpu(enable_mmu_tlb_prefetcher, NULL, 1);
    printk(KERN_INFO "Cortex-A76 store-stride and region prefetcher enabled on all cores\n");
}

MODULE_DESCRIPTION("Control Cortex-A76 Hardware Prefetcher on RPi5");
MODULE_LICENSE("GPL");