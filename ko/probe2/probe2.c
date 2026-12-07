/* Diagnostic module: proves that module_init runs on this kernel and reports
 * what misc_register() returns. Used to separate "init never ran" from
 * "the driver's own registration failed". */
#include <linux/module.h>
#include <linux/miscdevice.h>
#include <linux/fs.h>

static int probe2_open(struct inode *inode, struct file *file) { return 0; }

static const struct file_operations probe2_fops = {
	.owner = THIS_MODULE,
	.open  = probe2_open,
};

static struct miscdevice probe2_misc = {
	.minor = MISC_DYNAMIC_MINOR,
	.name  = "xagako_probe2",
	.mode  = 0666,
	.fops  = &probe2_fops,
};

static int __init probe2_init(void)
{
	int ret = misc_register(&probe2_misc);
	pr_info("xagako_probe2: init ran, misc_register=%d minor=%d\n",
		ret, probe2_misc.minor);
	return ret;
}

static void __exit probe2_exit(void)
{
	misc_deregister(&probe2_misc);
	pr_info("xagako_probe2: exit\n");
}

module_init(probe2_init);
module_exit(probe2_exit);
MODULE_DESCRIPTION("xaga-ko diagnostic probe");
MODULE_LICENSE("GPL");
