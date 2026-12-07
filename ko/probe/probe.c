/* Diagnostic module: proves that module_init runs on this kernel and reports
 * what misc_register() returns. Used to separate "init never ran" from
 * "the driver's own registration failed". */
#include <linux/module.h>
#include <linux/miscdevice.h>
#include <linux/fs.h>

static int probe_open(struct inode *inode, struct file *file) { return 0; }

static const struct file_operations probe_fops = {
	.owner = THIS_MODULE,
	.open  = probe_open,
};

static struct miscdevice probe_misc = {
	.minor = MISC_DYNAMIC_MINOR,
	.name  = "xagako_probe",
	.mode  = 0666,
	.fops  = &probe_fops,
};

static int __init probe_init(void)
{
	int ret = misc_register(&probe_misc);
	pr_info("xagako_probe: init ran, misc_register=%d minor=%d\n",
		ret, probe_misc.minor);
	return ret;
}

static void __exit probe_exit(void)
{
	misc_deregister(&probe_misc);
	pr_info("xagako_probe: exit\n");
}

module_init(probe_init);
module_exit(probe_exit);
MODULE_DESCRIPTION("xaga-ko diagnostic probe");
MODULE_LICENSE("GPL");
