/* Bootstrap experimental para o kernel Samsung; ainda nao testado no aparelho. */
#define main terminal_main
#include "init.c"
#undef main
#include <dirent.h>
#include <fcntl.h>
#include <sys/sysmacros.h>
#include <termios.h>
#include <stdlib.h>

static int write_value(const char *path, const char *value) {
    int fd = open(path, O_WRONLY);
    if (fd < 0) return -1;
    size_t size = strlen(value);
    int ok = write(fd, value, size) == (ssize_t)size;
    close(fd); return ok ? 0 : -1;
}
#include "ui_bootstrap.h"
static void wait_forever(void) { for (;;) sleep(10); }
int main(void) {
    mkdir("/dev", 0755);
    /* O kernel original nao tem CONFIG_DEVTMPFS. */
    if (mount("tmpfs", "/dev", "tmpfs", 0, "mode=0755") < 0) wait_forever();
    mknod("/dev/null", S_IFCHR | 0666, makedev(1, 3));
    mknod("/dev/zero", S_IFCHR | 0666, makedev(1, 5));
    mknod("/dev/random", S_IFCHR | 0666, makedev(1, 8));
    mknod("/dev/urandom", S_IFCHR | 0666, makedev(1, 9));
    mknod("/dev/tty", S_IFCHR | 0666, makedev(5, 0));
    mknod("/dev/console", S_IFCHR | 0600, makedev(5, 1));
    mkdir("/proc", 0755); mkdir("/sys", 0755); mkdir("/config", 0755);
    mount("proc", "/proc", "proc", 0, NULL);
    mount("sysfs", "/sys", "sysfs", 0, NULL);
    if (mount("configfs", "/config", "configfs", 0, NULL) < 0) wait_forever();
    const char *dirs[] = {
        "/config/usb_gadget/flip", "/config/usb_gadget/flip/strings/0x409",
        "/config/usb_gadget/flip/configs/c.1",
        "/config/usb_gadget/flip/configs/c.1/strings/0x409",
        "/config/usb_gadget/flip/functions/acm.usb0"
    };
    for (size_t i=0; i<sizeof dirs/sizeof dirs[0]; ++i)
        if (mkdir(dirs[i], 0755) < 0 && errno != EEXIST) wait_forever();
    struct setting { const char *name, *value; } values[] = {
        {"idVendor", "0x1d6b"}, {"idProduct", "0x0104"},
        {"strings/0x409/serialnumber", "flip-lab-experimental"},
        {"strings/0x409/manufacturer", "Pixel OS"},
        {"strings/0x409/product", "Linux experimental serial"},
        {"configs/c.1/strings/0x409/configuration", "Terminal ACM"}
    };
    for (size_t i=0; i<sizeof values/sizeof values[0]; ++i) {
        char path[256]; snprintf(path,sizeof path,"/config/usb_gadget/flip/%s",values[i].name);
        if (write_value(path,values[i].value) < 0) wait_forever();
    }
    if (symlink("/config/usb_gadget/flip/functions/acm.usb0",
                "/config/usb_gadget/flip/configs/c.1/acm.usb0") < 0) wait_forever();
    /* Major do ttyGS e dinamico; consultar sysfs em vez de fixar 502. */
    unsigned major_num=0, minor_num=0;
    FILE *dev = fopen("/sys/class/tty/ttyGS0/dev", "r");
    if (!dev || fscanf(dev,"%u:%u",&major_num,&minor_num) != 2) wait_forever();
    fclose(dev);
    if (mknod("/dev/ttyGS0", S_IFCHR | 0600, makedev(major_num,minor_num)) < 0) wait_forever();
    if (write_value("/config/usb_gadget/flip/UDC", "a600000.dwc3") < 0) wait_forever();
    start_ui();
    int fd;
    while ((fd=open("/dev/ttyGS0", O_RDWR)) < 0) sleep(1);
    struct termios tty;
    if (tcgetattr(fd,&tty) == 0) {
        tty.c_lflag |= ICANON | ECHO;
        tty.c_oflag |= OPOST | ONLCR;
        tcsetattr(fd,TCSANOW,&tty);
    }
    for (int i=0;i<3;++i) dup2(fd,i);
    if (fd>2) close(fd);
    /* Mounts ja estao feitos; o terminal pode reportar EBUSY, sem abortar. */
    return terminal_main();
}
