/*
 * "Unimplemented" device
 *
 * Copyright Linaro Limited, 2017
 * Written by Peter Maydell
 */

#ifndef HW_MISC_UNIMP_H
#define HW_MISC_UNIMP_H

#include "hw/core/qdev-properties.h"
#include "hw/core/sysbus.h"
#include "qapi/error.h"
#include "qom/object.h"

#define TYPE_UNIMPLEMENTED_DEVICE "unimplemented-device"

OBJECT_DECLARE_SIMPLE_TYPE(UnimplementedDeviceState, UNIMPLEMENTED_DEVICE)

struct UnimplementedDeviceState {
    SysBusDevice parent_obj;
    MemoryRegion iomem;
    unsigned offset_fmt_width;
    char *name;
    uint64_t size;
};

/**
 * juso_qemu_plugin_add_device: weak symbol for optional Juso plugin integration
 * @name: name of the device
 * @addr: base address of the device's MMIO region
 * @size: size of the device's MMIO region
 *
 * Weak symbol that allows Juso framework plugin to provide device implementations
 * at runtime via LD_PRELOAD. If the plugin library is loaded and supports the
 * requested device, it creates the device and returns 0. Otherwise returns non-zero.
 *
 * Returns: 0 if device was created by plugin, non-zero if plugin declined or unavailable
 */
extern int juso_qemu_plugin_add_device(const char *name,
                                        hwaddr addr,
                                        hwaddr size)
    __attribute__((weak));

/**
 * create_unimplemented_device: create and map a dummy device
 * @name: name of the device for debug logging
 * @base: base address of the device's MMIO region
 * @size: size of the device's MMIO region
 *
 * This utility function creates and maps an instance of unimplemented-device,
 * which is a dummy device which simply logs all guest accesses to
 * it via the qemu_log LOG_UNIMP debug log.
 * The device is mapped at priority -1000, which means that you can
 * use it to cover a large region and then map other devices on top of it
 * if necessary.
 *
 * Juso Integration: Before creating the stub device, this function checks for
 * the Juso plugin via weak symbol linkage. If juso_qemu_plugin_add_device is
 * available (library loaded via LD_PRELOAD) and returns 0, the plugin has
 * created the device and this function returns early. Otherwise, falls through
 * to create the default unimplemented stub device.
 */
static inline void create_unimplemented_device(const char *name,
                                               hwaddr base,
                                               hwaddr size)
{
    /* Juso plugin hook: check if external library provides device implementation */
    if (juso_qemu_plugin_add_device) {
        int rc = juso_qemu_plugin_add_device(name, base, size);
        if (rc == 0) {
            /* Plugin successfully created the device */
            return;
        }
        /* Plugin declined (device not supported) - fall through to stub */
    }

    /* Original QEMU behavior: create unimplemented stub device */
    DeviceState *dev = qdev_new(TYPE_UNIMPLEMENTED_DEVICE);

    qdev_prop_set_string(dev, "name", name);
    qdev_prop_set_uint64(dev, "size", size);
    sysbus_realize_and_unref(SYS_BUS_DEVICE(dev), &error_fatal);

    sysbus_mmio_map_overlap(SYS_BUS_DEVICE(dev), 0, base, -1000);
}

#endif
