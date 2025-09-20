void dump_segment(const char *name, struct kvm_segment *segment);

void dump_descriptor_table(const char *name, struct kvm_dtable *dtable);

void dump_mmio_write(struct kvm_run *run);

void dump_debug_info(int fd);

void dump_exit_io(struct kvm_run *run);