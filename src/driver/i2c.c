#include "i2c.h"

#include <fcntl.h>
#include <linux/i2c-dev.h>
#include <linux/i2c.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include <time.h>
#include <unistd.h> // for close

#include <log/log.h>

#include "../core/common.hh"

pthread_mutex_t i2c_mutex;

#define IIC_PORTS 4

static char *IIC_DEVS[IIC_PORTS] = {
    "/dev/i2c-0",
    "/dev/i2c-1",
    "/dev/i2c-2",
    "/dev/i2c-3",
};

static int g_iic_fds[IIC_PORTS];
static bool g_iic_report_once[IIC_PORTS] = {false};

// A chip that lost track of the clock can block a port. Each transfer then takes the whole timeout,
// which is 5 seconds by default, and all other ports wait as well. So use a short timeout, and after
// a few of them in a row only try again now and then.
#define IIC_TIMEOUT_MS 100 // the longest transfer takes about 5 ms
#define IIC_TIMEOUTS   3
#define IIC_RETRY_MS   5000

static int g_iic_timeouts[IIC_PORTS];
static int64_t g_iic_retry_at[IIC_PORTS];

static int64_t now_ms(void) {
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return now.tv_sec * 1000LL + now.tv_nsec / 1000000;
}

// Call with i2c_mutex locked
static int iic_transfer(int port, struct i2c_rdwr_ioctl_data *work_queue) {
    const int64_t start = now_ms();
    if (g_iic_timeouts[port] >= IIC_TIMEOUTS && start < g_iic_retry_at[port])
        return -1;

    const int ret = ioctl(g_iic_fds[port], I2C_RDWR, (unsigned long)work_queue);
    const int64_t end = now_ms();
    // Without an answer from the chip it fails at once, that does not block the port
    if (ret >= 0 || end - start < IIC_TIMEOUT_MS / 2) {
        g_iic_timeouts[port] = 0;
    } else {
        if (g_iic_timeouts[port] < IIC_TIMEOUTS && ++g_iic_timeouts[port] == IIC_TIMEOUTS)
            LOGE("Port %d:%s is blocked", port, IIC_DEVS[port]);
        g_iic_retry_at[port] = end + IIC_RETRY_MS;
    }
    return ret;
}

bool iic_is_port_ready(int port) {
    if (port < 0 || port >= IIC_PORTS) {
        LOGE("Port %d contains an invalid range [0=N/A,1=Right,2=Main,3=Left]", port);
        return false;
    } else if (g_iic_fds[port] < 0) {
        if (!g_iic_report_once[port]) {
            g_iic_report_once[port] = true;
            LOGE("Device %d:%s is not available [0=N/A,1=Right,2=Main,3=Left]", port, IIC_DEVS[port]);
        }
        return false;
    }
    return true;
}

void iic_init() {
    pthread_mutex_init(&i2c_mutex, NULL);

    // Offset starts with 1 as it is not referenced thus far.
    for (int i = 1; i < IIC_PORTS; ++i) {
        g_iic_fds[i] = open(IIC_DEVS[i], O_RDONLY);
        if (iic_is_port_ready(i))
            ioctl(g_iic_fds[i], I2C_TIMEOUT, IIC_TIMEOUT_MS / 10); // in units of 10 ms
    }
}

static uint8_t iic_read(int port, uint8_t slave_address, uint16_t reg_address) {
    struct i2c_rdwr_ioctl_data work_queue;
    struct i2c_msg msgs[2];

    uint8_t val = 0;
    int ret;

    work_queue.nmsgs = 2;
    work_queue.msgs = msgs;

    val = (unsigned char)reg_address;
    (work_queue.msgs[0]).len = 1;
    (work_queue.msgs[0]).flags = 0;
    (work_queue.msgs[0]).addr = slave_address;
    (work_queue.msgs[0]).buf = &val;

    (work_queue.msgs[1]).len = 1;
    (work_queue.msgs[1]).flags = 1;
    (work_queue.msgs[1]).addr = slave_address;
    (work_queue.msgs[1]).buf = &val;

    ret = iic_transfer(port, &work_queue);
    if (ret < 0) {
        // LOGI("iic_read[%x.%x] failed.",slave_address, reg_address);
        val = 0;
    }
    return val;
}

static int iic_read_n(int port, uint8_t slave_address, uint16_t reg_address, uint8_t *reg_data, uint16_t len) {
    struct i2c_rdwr_ioctl_data work_queue;
    struct i2c_msg msgs[2];
    uint8_t val = 0;

    work_queue.nmsgs = 2;
    work_queue.msgs = msgs;

    val = (unsigned char)reg_address;
    (work_queue.msgs[0]).len = 1;
    (work_queue.msgs[0]).flags = 0;
    (work_queue.msgs[0]).addr = slave_address;
    (work_queue.msgs[0]).buf = &val;

    (work_queue.msgs[1]).len = len;
    (work_queue.msgs[1]).flags = 1;
    (work_queue.msgs[1]).addr = slave_address;
    (work_queue.msgs[1]).buf = reg_data;

    return iic_transfer(port, &work_queue);
}

static int iic_write(int port, uint8_t slave_address, uint16_t reg_address, uint16_t reg_val) {
    struct i2c_rdwr_ioctl_data work_queue;
    struct i2c_msg msgs;
    uint8_t obuf[2];
    int ret;

    work_queue.nmsgs = 1;
    work_queue.msgs = &msgs;
    msgs.buf = obuf;

    (work_queue.msgs[0]).len = 2;
    (work_queue.msgs[0]).flags = 0;
    (work_queue.msgs[0]).addr = slave_address;
    (work_queue.msgs[0]).buf[0] = reg_address;
    (work_queue.msgs[0]).buf[1] = reg_val;

    ret = iic_transfer(port, &work_queue);
    if (ret < 0) {
        // LOGI("iic_write[%x.%x]<-%x failed.",slave_address, reg_address, reg_val);
        ret = 0;
    }
    return ret;
}

static int iic_write_n(int port, uint8_t slave_address, uint8_t reg_address, uint8_t *reg_val, uint16_t len) {
    struct i2c_rdwr_ioctl_data work_queue;
    struct i2c_msg msgs;
    int ret;

    work_queue.nmsgs = 1;
    work_queue.msgs = &msgs;

    if ((work_queue.msgs[0].buf = (unsigned char *)malloc((len + 1) * sizeof(unsigned char))) == NULL) {
        // LOGI("buf memery alloc error...");
        return -1;
    }

    (work_queue.msgs[0]).len = len + 1;
    (work_queue.msgs[0]).flags = 0;
    (work_queue.msgs[0]).addr = slave_address;
    (work_queue.msgs[0]).buf[0] = reg_address;

    for (uint16_t i = 1; i <= len; i++)
        (work_queue.msgs[0]).buf[i] = reg_val[i - 1];

    ret = iic_transfer(port, &work_queue);
    if (ret < 0) {
        // LOGI("iic_write_n[%x.%x] failed.",slave_address, reg_address);
        ret = 0;
    }
    free(work_queue.msgs[0].buf);
    return ret;
}

bool i2c_is_blocked(int port) {
    pthread_mutex_lock(&i2c_mutex);
    const bool is_blocked = g_iic_timeouts[port] >= IIC_TIMEOUTS;
    pthread_mutex_unlock(&i2c_mutex);
    return is_blocked;
}

uint8_t i2c_read(int port, uint8_t slave_address, uint8_t addr) {
    uint8_t val = 0;

    if (!iic_is_port_ready(port)) {
        return 0;
    }

    pthread_mutex_lock(&i2c_mutex);
    val = iic_read(port, slave_address, addr);
    pthread_mutex_unlock(&i2c_mutex);

    return val;
}

int8_t i2c_read_n(int port, uint8_t slave_address, uint8_t addr, uint8_t *data, uint16_t len) {
    if (!iic_is_port_ready(port)) {
        return -1;
    }

    pthread_mutex_lock(&i2c_mutex);
    const int ret = iic_read_n(port, slave_address, addr, data, len);
    pthread_mutex_unlock(&i2c_mutex);

    return ret < 0 ? -1 : 0;
}

int i2c_write(int port, uint8_t slave_address, uint8_t addr, uint8_t val) {
    int ret = -1;

    if (!iic_is_port_ready(port)) {
        return ret;
    }

    pthread_mutex_lock(&i2c_mutex);
    ret = iic_write(port, slave_address, addr, val);
    pthread_mutex_unlock(&i2c_mutex);

    return ret;
}

int8_t i2c_write_n(int port, uint8_t slave_address, uint8_t addr, uint8_t *val, uint16_t len) {
    int ret = -1;

    if (!iic_is_port_ready(port)) {
        return ret;
    }

    pthread_mutex_lock(&i2c_mutex);
    iic_write_n(port, slave_address, addr, val, len);
    pthread_mutex_unlock(&i2c_mutex);

    return 0;
}
