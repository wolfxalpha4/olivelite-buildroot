#define _GNU_SOURCE
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mount.h>
#include <sys/stat.h>
#include <unistd.h>

int main(void) {
    mkdir("/dev", 0755);
    mkdir("/proc", 0755);
    mkdir("/sys", 0755);
    mkdir("/mnt", 0755);

    mount("devtmpfs", "/dev", "devtmpfs", 0, NULL);
    mount("proc", "/proc", "proc", 0, NULL);
    mount("sysfs", "/sys", "sysfs", 0, NULL);

    struct stat st;
    for (int i = 0; i < 100; i++) {
        if (stat("/dev/mmcblk1p2", &st) == 0)
            break;
        usleep(100000);
    }

    if (mount("/dev/mmcblk1p2", "/mnt", "ext2", 0, NULL) != 0 &&
        mount("/dev/mmcblk1p2", "/mnt", "ext4", 0, NULL) != 0) {
        fprintf(stderr, "initrd: failed to mount /dev/mmcblk1p2: %s\n", strerror(errno));
        for (;;) sleep(10);
    }

    umount("/proc");
    umount("/sys");
    mount("/dev", "/mnt/dev", NULL, MS_MOVE, NULL);

    if (chdir("/mnt") != 0 ||
        mount(".", "/", NULL, MS_MOVE, NULL) != 0 ||
        chroot(".") != 0 ||
        chdir("/") != 0) {
        fprintf(stderr, "initrd: switch_root failed: %s\n", strerror(errno));
        for (;;) sleep(10);
    }

    char *argv[] = { "/sbin/init", NULL };
    char *envp[] = { "HOME=/root", "TERM=linux", "PATH=/bin:/sbin:/usr/bin:/usr/sbin", NULL };
    execve("/sbin/init", argv, envp);
    fprintf(stderr, "initrd: execve /sbin/init failed: %s\n", strerror(errno));
    for (;;) sleep(10);
    return 1;
}
