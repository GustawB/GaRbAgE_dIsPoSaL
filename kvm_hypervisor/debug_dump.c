#include <errno.h>
#include <stdio.h>
#include <sys/ioctl.h>
#include <linux/kvm.h>

#include "debug_dump.h"

void dump_segment(const char *name, struct kvm_segment *segment) {
    printf("%s: base: 0x%04llx; limit: 0x%04x; selector: 0x%04x; type: 0x%04x\n",
            name, segment->base, segment->limit, segment->selector, segment->type);
}

void dump_descriptor_table(const char *name, struct kvm_dtable *dtable) {
    printf("%s: base: 0x%04llx; limit: 0x%04x\n", name, dtable->base, dtable->limit);
}

void dump_mmio_write(struct kvm_run *run) {
    printf("phys_addr: 0x%08llx; len: %d; is_write: %d; data: ", run->mmio.phys_addr, run->mmio.len, run->mmio.is_write);
    for (int i = 0; i < run->mmio.len; ++i) {
        printf("%d ", run->mmio.data[i]);
    }
    putchar('\n');
}

void dump_debug_info(int fd) {
    struct kvm_regs regs;
    if (ioctl(fd, KVM_GET_REGS, &regs) == -1) {
        printf("ioctl KVM_GET_REGS failed with errno: %d\n", errno);
        return;
    }

    printf("rax: 0x%04llx; rbx: 0x%04llx; rcx: 0x%04llx; rdx: 0x%04llx;\n",
            regs.rax, regs.rbx, regs.rcx, regs.rdx);
    printf("rsi: 0x%04llx; rdi: 0x%04llx; rsp: 0x%04llx; rbp: 0x%04llx;\n",
            regs.rsi, regs.rdi, regs.rsp, regs.rbp);
    printf("r8: 0x%04llx; r9: 0x%04llx; r10: 0x%04llx; r11: 0x%04llx;\n",
            regs.r8, regs.r9, regs.r10, regs.r11);
    printf("r12: 0x%04llx; r13: 0x%04llx; r14: 0x%04llx; r15: 0x%04llx;\n",
            regs.r12, regs.r13, regs.r14, regs.r15);
    printf("rip: 0x%08llx; rflags: 0x%04llx;\n", regs.rip, regs.rflags);

    struct kvm_sregs sregs;
    if (ioctl(fd, KVM_GET_SREGS, &sregs) == -1) {
        printf("ioctl KVM_GET_REGS failed with errno: %d\n", errno);
        return;
    }

    dump_segment("cs", &sregs.cs);
    dump_segment("ds", &sregs.ds);
    dump_segment("es", &sregs.es);
    dump_segment("fs", &sregs.fs);
    dump_segment("gs", &sregs.gs);
    dump_segment("ss", &sregs.ss);

    dump_descriptor_table("gdt", &sregs.gdt);
    dump_descriptor_table("idt", &sregs.idt);
}

void dump_exit_io(struct kvm_run *run) {
    printf("direction: %d; size: %d; port: 0x%04x; count: %d; data_offset: 0x%04llx\n",
        run->io.direction, run->io.size, run->io.port, run->io.count, run->io.data_offset);
}