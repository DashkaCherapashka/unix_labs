#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/blkdev.h>
#include <linux/genhd.h>
#include <linux/bio.h>
#include <linux/uaccess.h>

#define DEVICE_NAME "block_zero"
#define SECTOR_SIZE 512
#define N_SECTORS 1024

static int major_number;
static struct gendisk *gd;
static struct request_queue *queue;
static spinlock_t lock;

static void block_zero_request_fn(struct request_queue *q)
{
    struct request *req;

    while ((req = blk_fetch_request(q)) != NULL) {
        if (rq_data_dir(req) == READ) {
            struct bio_vec bvec;
            struct req_iterator iter;

            rq_for_each_segment(bvec, req, iter) {
                void *buffer;
                unsigned long len;
                struct page *page;
                unsigned int offset;

                page = bvec.bv_page;
                offset = bvec.bv_offset;
                len = bvec.bv_len;

                buffer = kmap_atomic(page);
                memset(buffer + offset, 0, len);
                kunmap_atomic(buffer);
            }
            
            blk_end_request(req, BLK_STS_OK);
        } else {
            printk(KERN_WARNING "block_zero: Write operation not supported\n");
            blk_end_request(req, BLK_STS_IOERR);
        }
    }
}

static const struct block_device_operations fops = {
    .owner = THIS_MODULE,
};

static int __init block_zero_init(void)
{
    int err;

    major_number = register_blkdev(0, DEVICE_NAME);
    if (major_number <= 0) {
        printk(KERN_ALERT "block_zero: Failed to register block device\n");
        return -EBUSY;
    }

    queue = blk_init_queue(block_zero_request_fn, &lock);
    if (!queue) {
        unregister_blkdev(major_number, DEVICE_NAME);
        return -ENOMEM;
    }

    blk_queue_logical_block_size(queue, SECTOR_SIZE);

    gd = alloc_disk(1);
    if (!gd) {
        blk_cleanup_queue(queue);
        unregister_blkdev(major_number, DEVICE_NAME);
        return -ENOMEM;
    }

    gd->major = major_number;
    gd->first_minor = 0;
    gd->fops = &fops;
    gd->private_data = queue;
    strcpy(gd->disk_name, DEVICE_NAME);
    
    set_capacity(gd, N_SECTORS);

    add_disk(gd);

    printk(KERN_INFO "block_zero: Module loaded. Device /dev/%s created.\n", DEVICE_NAME);
    return 0;
}

static void __exit block_zero_exit(void)
{
    del_gendisk(gd);
    put_disk(gd);
    blk_cleanup_queue(queue);
    unregister_blkdev(major_number, DEVICE_NAME);
    printk(KERN_INFO "block_zero: Module unloaded.\n");
}

module_init(block_zero_init);
module_exit(block_zero_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Student");
MODULE_DESCRIPTION("Block device simulator similar to /dev/zero");