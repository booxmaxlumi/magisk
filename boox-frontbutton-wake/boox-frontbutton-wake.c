/* boox-frontbutton-wake - a long press of the front button wakes an Onyx Boox from suspend (Magisk module).
 *
 * The key driver holds no wake lock: after a key event the device may suspend again within milliseconds, before the
 * long press is over, and nothing wakes it. EPOLLWAKEUP keeps the device awake from an event until this reader waits
 * again; by then it holds a kernel wake lock for as long as the key is down. It only reads the button, Android still
 * gets it.
 *
 * Usage: boox-frontbutton-wake DEVICE CODE LONG-PRESS-SECONDS
 *        DEVICE: a path, or a part of the name of the input device
 * Test hook: FRONTBUTTON_POWER (instead of /sys/power)
 */
#include <errno.h>
#include <fcntl.h>
#include <linux/input.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/epoll.h>
#include <sys/ioctl.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

/* the wake lock with its timeout in nanoseconds, after which the kernel releases it by itself */
#define LOCK "boox_frontbutton"
#define WHILE_DOWN LOCK " 60000000000\n"   /* the longest hold that is covered */
#define AFTER_RELEASE LOCK " 5000000000\n" /* time for others to see the release */

static void say(const char *what)
{
    char stamp[32];
    time_t now = time(NULL);
    strftime(stamp, sizeof stamp, "%Y-%m-%d %H:%M:%S UTC", gmtime(&now));
    printf("%s %s\n", stamp, what);
}

static void write_power(const char *name, const char *text)
{
    const char *dir = getenv("FRONTBUTTON_POWER");
    char path[256];
    snprintf(path, sizeof path, "%s/%s", dir ? dir : "/sys/power", name);
    FILE *file = fopen(path, "a");
    int failed = !file || fputs(text, file) < 0;
    if (file && fclose(file) != 0)
        failed = 1;
    if (failed)
        say("wake lock failed");
}

static void wake_device(void)
{
    int status;
    pid_t pid = fork();
    if (pid == 0) {
        execlp("input", "input", "keyevent", "KEYCODE_WAKEUP", (char *)NULL);
        _exit(127);
    }
    if (pid < 0 || waitpid(pid, &status, 0) != pid || status != 0)
        say("long press: waking failed");
    else
        say("long press: woken");
}

static long long now_ms(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1000LL + t.tv_nsec / 1000000;
}

static int open_device(const char *wanted)
{
    if (wanted[0] == '/')
        return open(wanted, O_RDONLY | O_CLOEXEC);
    for (int i = 0; i < 64; i++) {
        char path[32], name[256] = "";
        snprintf(path, sizeof path, "/dev/input/event%d", i);
        int fd = open(path, O_RDONLY | O_CLOEXEC);
        if (fd < 0)
            continue;
        if (ioctl(fd, EVIOCGNAME(sizeof name - 1), name) > 0 && strstr(name, wanted))
            return fd;
        close(fd);
    }
    return -1;
}

int main(int argc, char **argv)
{
    if (argc != 4) {
        fprintf(stderr, "usage: boox-frontbutton-wake DEVICE CODE LONG-PRESS-SECONDS\n");
        return 2;
    }
    int code = atoi(argv[2]);
    long long long_press_ms = (long long)(atof(argv[3]) * 1000);
    setvbuf(stdout, NULL, _IOLBF, 0);

    int fd = open_device(argv[1]);
    if (fd < 0) {
        say("input device not found");
        return 1;
    }
    int poller = epoll_create1(EPOLL_CLOEXEC);
    struct epoll_event wanted = {.events = EPOLLIN | EPOLLWAKEUP};
    if (poller < 0 || epoll_ctl(poller, EPOLL_CTL_ADD, fd, &wanted) != 0) {
        say("epoll failed");
        return 1;
    }
    say("started");

    long long deadline = 0; /* when the held key counts as a long press; 0: nothing to wait for */
    for (;;) {
        long long left = -1;
        if (deadline) {
            left = deadline - now_ms();
            if (left < 0)
                left = 0;
        }
        struct epoll_event ready;
        int count = epoll_wait(poller, &ready, 1, (int)left);
        if (count < 0 && errno == EINTR)
            continue;
        if (count < 0)
            break;
        if (count == 0) {
            deadline = 0;
            wake_device();
            continue;
        }
        struct input_event event;
        if (read(fd, &event, sizeof event) != sizeof event)
            break;
        if (event.type != EV_KEY || event.code != code)
            continue;
        if (event.value == 1) {
            write_power("wake_lock", WHILE_DOWN);
            deadline = now_ms() + long_press_ms;
        } else if (event.value == 0) {
            deadline = 0;
            /* a new timeout never shortens a held wake lock: release it first (EPOLLWAKEUP keeps the device awake) */
            write_power("wake_unlock", LOCK "\n");
            write_power("wake_lock", AFTER_RELEASE);
        }
    }
    say("event stream ended");
    return 1;
}
