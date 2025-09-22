#include <linux/init.h>
#include <linux/module.h>
#include <linux/fs.h>
#include <linux/kernel.h>
#include <linux/uaccess.h>
#include <linux/mutex.h>
#include <linux/slab.h>
#include <linux/string.h>

#define DEVICE_NAME "calculator"
#define BUF_LEN 4096

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Lavrentev Yfim");
MODULE_DESCRIPTION("CULCULATOR");
MODULE_VERSION("1.0");
//глобальные переменные
static  int major_number ;
static char culculator_buffer[BUF_LEN];
static int last_result = 0;
static DEFINE_MUTEX(culculator_mutex);
//прототипы функций
static int culculator_arichmetics(const char *input, int len);
static int culculator_open(struct inode *inode, struct file *file);
static int culculator_release(struct inode *inode, struct file *file);
static ssize_t culculator_read(struct file *file, char __user *buffer, size_t length, loff_t *offset);
static ssize_t culculator_write(struct file *file, const char __user *buffer, size_t length, loff_t *offset); 
//реализация ф-ий
static int culculator_arichmetics(const char *input, int len) {
    char *buffer = kmalloc(len + 1, GFP_KERNEL);
    if (!buffer) {
        printk(KERN_ERR "calculator: Failed to allocate memory\n");
        return -ENOMEM;
    }
    
    if (copy_from_user(buffer, input, len)) {
        kfree(buffer);
        return -EFAULT;
    }
    buffer[len] = '\0';
    
    printk(KERN_INFO "calculator: Received input: %s\n", buffer);
    
    int num1, num2;
    char operator;
    int parsed = sscanf(buffer, "%d%c%d", &num1, &operator, &num2);
    
    kfree(buffer);
    
    if (parsed != 3) {
        printk(KERN_ERR "calculator: Invalid input format\n");
        return -EINVAL;
    }
    
    switch (operator) {
        case '+':
            last_result = num1 + num2;
            printk(KERN_INFO "calculator: %d + %d = %d\n", num1, num2, last_result);
            break;
        case '-':
            last_result = num1 - num2;
            printk(KERN_INFO "calculator: %d - %d = %d\n", num1, num2, last_result);
            break;
        default:
            printk(KERN_ERR "calculator: Unsupported operator: %c\n", operator);
            return -EINVAL;
    }
    
    return 0;
}

static int culculator_open(struct inode *inode, struct file *file) {
    printk(KERN_INFO "calculator: Device opened\n");
    return 0;
}

static int culculator_release(struct inode *inode, struct file *file) {
    printk(KERN_INFO "calculator: Device closed\n");
    return 0;
}

static ssize_t culculator_read(struct file *file, char __user *buffer, size_t length, loff_t *offset) {
    int bytes_to_copy;
    int bytes_copied;
    
    mutex_lock(&culculator_mutex);
    
    snprintf(culculator_buffer, sizeof(culculator_buffer), "%d\n", last_result);
    
    bytes_to_copy = strlen(culculator_buffer);
    
    if (*offset >= bytes_to_copy) {
        mutex_unlock(&culculator_mutex);
        return 0;
    }
    
    if (bytes_to_copy > length) {
        bytes_to_copy = length;
    }
    
    bytes_copied = copy_to_user(buffer, culculator_buffer + *offset, bytes_to_copy);
    if (bytes_copied != 0) {
        printk(KERN_ERR "calculator: Failed to copy data to user space\n");
        mutex_unlock(&culculator_mutex);
        return -EFAULT;
    }
    
    *offset += bytes_to_copy;
    printk(KERN_INFO "calculator: Read %d bytes, result: %d\n", bytes_to_copy, last_result);
    
    mutex_unlock(&culculator_mutex);
    return bytes_to_copy;
}

static ssize_t culculator_write(struct file *file, const char __user *buffer, size_t length, loff_t *offset) {
    int ret;
    
    if (length == 0) {
        return 0;
    }
    
    mutex_lock(&culculator_mutex);
    
    printk(KERN_INFO "calculator: Write operation, length: %zu\n", length);
    
    ret = culculator_arichmetics(buffer, length);
    if (ret < 0) {
        mutex_unlock(&culculator_mutex);
        return ret;
    }
    
    mutex_unlock(&culculator_mutex);
    return length;
}

static struct file_operations fops = {
    .owner = THIS_MODULE,
    .open = culculator_open,
    .read = culculator_read,
    .write = culculator_write,
    .release = culculator_release,
};

static int __init culculator_init(void) {
    printk(KERN_INFO "calculator: Initializing the calculator driver\n");
    
    major_number = register_chrdev(0, DEVICE_NAME, &fops);
    if (major_number < 0) {
        printk(KERN_ALERT "calculator: Failed to register a major number\n");
        return major_number;
    }
    
    printk(KERN_INFO "calculator: Registered with major number %d\n", major_number);
    printk(KERN_INFO "calculator: To create device file, run: sudo mknod /dev/%s c %d 0\n", DEVICE_NAME, major_number);
    
    return 0;
}

static void __exit culculator_exit(void) {
    unregister_chrdev(major_number, DEVICE_NAME);
    printk(KERN_INFO "calculator: Calculator driver unloaded\n");
}

//регистрация init и exit ф-ий
module_init(culculator_init);
module_exit(culculator_exit);