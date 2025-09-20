#define _POSIX_C_SOURCE 200809L // checking version someday would be nice

#include <fcntl.h>
#include <stdio.h>
#include <errno.h>
#include <unistd.h>
#include <stdint.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/ioctl.h>
#include <linux/kvm.h>

#include "debug_dump.h"

#define VM_MEMORY 0x100000000 // 4GBs of memory
//#define VM_MEMORY 0x1000

const uint8_t code[] = {
 	0xba, 0xf8, 0x03, /* mov $0x3f8, %dx */
 	0x00, 0xd8,       /* add %bl, %al */
 	0x04, '0',        /* add $'0', %al */
 	0xee,             /* out %al, (%dx) */
 	0xb0, '\n',       /* mov $'\n', %al */
 	0xee,             /* out %al, (%dx) */
 	0xf4,             /* hlt */
};

/*const uint8_t code[] = {
    //0xB0, 0x00,
    0xB4, 0x04,
    0xCD, 0x10,
};*/

int close_fd(int fd) {
    if (close(fd) == -1) {
        printf("Close failed with errno: %d\n", errno);
        return 1;
    }
    return 0;
}

int main () {
    int ret = 0;

    int kvm = open("/dev/kvm", O_RDWR | O_CLOEXEC);
    if (kvm == -1) {
        printf("Open failed with errno: %d\n", errno);
        return 1;
    }

    ret = ioctl(kvm, KVM_GET_API_VERSION, NULL);
    if (ret == -1) {
        printf("ioctl KVM_GET_API_VERSION failed with errno: %d\n", errno);
        ret = 1;
        goto close_kvm;  
    }
    if (ret != 12) {
        printf("Invalid API version\n");
        ret = 1;
        goto close_kvm;
    }

    int vmfd = ioctl(kvm, KVM_CREATE_VM, (unsigned long)0);
    if (vmfd == -1) {
        printf("ioctl KVM_CREATE_VM failed with errno: %d\n", errno);
        ret = 1;
        goto close_kvm;
    }

    if (ioctl(vmfd, KVM_CREATE_IRQCHIP, NULL) == -1) {
        printf("ioctl KVM_CREATE_IRQCHIP failed with errno: %d\n", errno);
        ret = 1;
        goto munmap_vmmem;
    }
    
    struct kvm_pit_config config = {
        .flags = KVM_PIT_SPEAKER_DUMMY,
    };

    if (ioctl(vmfd, KVM_CREATE_PIT2, &config) == -1) {
        printf("ioctl KVM_CREATE_PIT2 failed with errno: %d\n", errno);
        ret = 1;
        goto munmap_vmmem;
    }

    void* vmmem = mmap(NULL, VM_MEMORY, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    memcpy(vmmem + 0x1000, code, sizeof(code));

    struct kvm_userspace_memory_region vmmmap = {
        .slot = 0,
        .guest_phys_addr = 0x0000,
        .memory_size = VM_MEMORY,
        .userspace_addr = (uint64_t)vmmem,
    };
    if (ioctl(vmfd, KVM_SET_USER_MEMORY_REGION, &vmmmap) == -1) {
        printf("ioctl KVM_SET_USER_MEMORY_REGION failed with errno: %d\n", errno);
        ret = 1;
        goto munmap_vmmem;
    }

    int vcpufd = ioctl(vmfd, KVM_CREATE_VCPU, (unsigned long)0);
    if (vcpufd == -1) {
        printf("ioctl KVM_CREATE_VCPU failed with errno: %d\n", errno);
        ret = 1;
        goto munmap_vmmem;
    }

    int vcpu_mmap_size = ioctl(kvm, KVM_GET_VCPU_MMAP_SIZE, NULL);
    if (vcpu_mmap_size == -1) {
        printf("ioctl KVM_GET_VCPU_MMAP_SIZE failed with errno: %d\n", errno);
        ret = 1;
        goto close_vcpufd;
    }
    struct kvm_run* kvm_run_0 = mmap(NULL, vcpu_mmap_size, PROT_READ | PROT_WRITE, MAP_SHARED, vcpufd, 0);

    struct kvm_sregs sregs;
    if (ioctl(vcpufd, KVM_GET_SREGS, &sregs) == -1) {
        printf("ioctl KVM_GET_SREGS failed with errno: %d\n", errno);
        ret = 1;
        goto munmap_vmcpus_mem;
    }
    sregs.cs.base = 0;
    sregs.cs.selector = 0;
    if (ioctl(vcpufd, KVM_SET_SREGS, &sregs) == -1) {
        printf("ioctl KVM_SET_SREGS failed with errno: %d\n", errno);
        ret = 1;
        goto munmap_vmcpus_mem;
    }

    /*struct kvm_regs regs = {
        .rip = 0x1000,
        .rax = 3,
        .rbx = 4,
        .rflags = 0x2,
    };
    if (ioctl(vcpufd, KVM_SET_REGS, &regs) == -1) {
        printf("ioctl KVM_SET_REGS failed with errno: %d\n", errno);
        ret = 1;
        goto munmap_vmcpus_mem;
    }*/

    while (1) {
        if (ioctl(vcpufd, KVM_RUN, NULL) == -1) {
            printf("ioctl KVM_RUN failed with errno: %d\n", errno);
            ret = 1;
            goto munmap_vmcpus_mem;
        }

        dump_debug_info(vcpufd);

        switch (kvm_run_0->exit_reason) {
            case KVM_EXIT_HLT:
                puts("KVM_EXIT_HLT");
                goto munmap_vmcpus_mem;
            case KVM_EXIT_IO:
                if (kvm_run_0->io.direction == KVM_EXIT_IO_OUT &&
                    kvm_run_0->io.size == 1 &&
                    kvm_run_0->io.port == 0x3f8 &&
                    kvm_run_0->io.count == 1) {
                        putchar(*(((char *)kvm_run_0) + kvm_run_0->io.data_offset));
                        putchar('\n');
                        continue;
                    }
                else {
                    puts("unhandled KVM_EXIT_IO");
                    dump_exit_io(kvm_run_0);
                    ret = 1;
                    goto munmap_vmcpus_mem;
                }
            case KVM_EXIT_FAIL_ENTRY:
                printf("KVM_EXIT_FAIL_ENTRY: hardware_entry_failure_reason = 0x%llx",
                    (unsigned long long)kvm_run_0->fail_entry.hardware_entry_failure_reason);
                ret = 1;
                goto munmap_vmcpus_mem;
            case KVM_EXIT_INTERNAL_ERROR:
                printf("KVM_EXIT_INTERNAL_ERROR: suberror = 0x%x", kvm_run_0->internal.suberror);
                ret = 1;
                goto munmap_vmcpus_mem;
            case KVM_EXIT_MMIO:
                if (kvm_run_0->mmio.is_write) {
                    dump_mmio_write(kvm_run_0);
                    
                } else {
                    printf("%llu\n", kvm_run_0->mmio.phys_addr);
                }
                goto munmap_vmcpus_mem;
            default:
                printf("Unrecognized exit reason (%d). Exiting...\n", kvm_run_0->exit_reason);
                ret = 1;
                goto munmap_vmcpus_mem;
        } 
    }

// TODO check mmap output
munmap_vmcpus_mem:
    munmap(kvm_run_0, vcpu_mmap_size);
close_vcpufd:
    ret = close_fd(vcpufd);
munmap_vmmem:
    munmap(vmmem, VM_MEMORY);
close_vmfd:
    ret = close_fd(vmfd);
close_kvm:
    ret = close_fd(kvm);
out:
    return ret;
}