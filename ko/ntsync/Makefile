# ntsync as an out-of-tree module.
#
# Same driver WildKernels backports into GKI 5.10, kept out of tree so it can be
# built against a cached kernel header set instead of rebuilding the kernel.
obj-m += ntsync.o

ccflags-y += -I$(src)/../include
# Supplies lockdep_assert()/LOCK_STATE_* that only exist in patched trees.
ccflags-y += -include $(src)/../include/ntsync_compat.h
