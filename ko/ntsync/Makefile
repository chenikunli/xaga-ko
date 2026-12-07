# ntsync as an out-of-tree module.
#
# The driver is the same source WildKernels backports into GKI 5.10; it is kept
# out of tree here so it can be built against a cached, already-compiled kernel
# tree (headers + Module.symvers) instead of rebuilding the whole kernel.
obj-m += ntsync.o

ccflags-y += -I$(src)/../include
