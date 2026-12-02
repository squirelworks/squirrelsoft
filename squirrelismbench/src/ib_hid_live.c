#include "ib_hid.h"

#include <stdio.h>
#include <string.h>

#ifdef IB_HAVE_LIBUSB
#include <libusb.h>

static int capture(libusb_device_handle *device,
                   const struct libusb_interface_descriptor *iface,
                   unsigned char endpoint, IbHidReportKind kind, char *err, int cap)
{
    unsigned char report[64];
    int length = 0;
    int number = iface->bInterfaceNumber;
    int rc = libusb_set_auto_detach_kernel_driver(device, 1);
    if (rc != 0) goto usb_error;
    rc = libusb_claim_interface(device, number);
    if (rc != 0) goto usb_error;

    /* Save the current protocol so the kernel can resume using the device. */
    unsigned char protocol;
    rc = libusb_control_transfer(device, 0xa1, 0x03, 0, number, &protocol, 1, 1000);
    if (rc == 1) {
        rc = libusb_control_transfer(device, 0x21, 0x0b, 0, number, NULL, 0, 1000);
        if (rc == 0) {
            fprintf(stderr, "Press a test key or move the selected device within 5 seconds.\n");
            rc = libusb_interrupt_transfer(device, endpoint, report, sizeof report, &length, 5000);
            int restored = libusb_control_transfer(device, 0x21, 0x0b, protocol,
                                                   number, NULL, 0, 1000);
            if (restored < 0) rc = restored;
        }
    } else if (rc == 0) {
        rc = LIBUSB_ERROR_IO;
    }
    int released = libusb_release_interface(device, number);
    if (rc == 0 && released < 0) rc = released;
    if (rc != 0) goto usb_error;

    if ((kind == IB_HID_KIND_BOOT_KEYBOARD && length != 8) ||
        (kind == IB_HID_KIND_BOOT_MOUSE && length != 3 && length != 4)) {
        snprintf(err, cap, "unexpected boot report length: %d", length);
        return -1;
    }
    printf("live %s: received %d-byte boot report → PASS\n", ib_hid_kind_name(kind), length);
    return 0;

usb_error:
    snprintf(err, cap, "live USB HID: %s", libusb_error_name(rc));
    return -1;
}
#endif

int ib_hid_live_test(const char *selector, IbHidReportKind kind, char *err, int cap)
{
    unsigned int vid, pid;
    int end = 0;
    if (strlen(selector) != 9 || selector[4] != ':' ||
        strspn(selector, "0123456789abcdefABCDEF") != 4 ||
        strspn(selector + 5, "0123456789abcdefABCDEF") != 4 ||
        sscanf(selector, "%4x:%4x%n", &vid, &pid, &end) != 2 || end != 9 ||
        !vid || !pid) {
        snprintf(err, cap, "expected explicit USB device as VID:PID (four hex digits each)");
        return -1;
    }
#ifdef IB_HAVE_LIBUSB
    libusb_context *context = NULL;
    int rc = libusb_init(&context);
    if (rc != 0) {
        snprintf(err, cap, "libusb initialization: %s", libusb_error_name(rc));
        return -1;
    }
    libusb_device **devices;
    ssize_t count = libusb_get_device_list(context, &devices);
    if (count < 0) {
        snprintf(err, cap, "USB enumeration: %s", libusb_error_name((int)count));
        libusb_exit(context);
        return -1;
    }
    libusb_device *selected = NULL;
    int matches = 0;
    for (ssize_t i = 0; i < count; i++) {
        struct libusb_device_descriptor descriptor;
        if (libusb_get_device_descriptor(devices[i], &descriptor) == 0 &&
            descriptor.idVendor == vid && descriptor.idProduct == pid) {
            selected = devices[i];
            matches++;
        }
    }

    int result = -1;
    if (matches != 1) {
        snprintf(err, cap, "%s USB devices match %s", matches ? "multiple" : "no", selector);
    } else {
        struct libusb_config_descriptor *config;
        rc = libusb_get_active_config_descriptor(selected, &config);
        if (rc == 0) {
            const struct libusb_interface_descriptor *iface = NULL;
            unsigned char endpoint = 0;
            int protocol = kind == IB_HID_KIND_BOOT_KEYBOARD ? 1 : 2;
            for (int i = 0; i < config->bNumInterfaces && !iface; i++) {
                const struct libusb_interface *interface = &config->interface[i];
                for (int j = 0; j < interface->num_altsetting && !iface; j++) {
                    const struct libusb_interface_descriptor *alt = &interface->altsetting[j];
                    if (alt->bAlternateSetting != 0 || alt->bInterfaceClass != LIBUSB_CLASS_HID ||
                        alt->bInterfaceSubClass != 1 || alt->bInterfaceProtocol != protocol)
                        continue;
                    for (int k = 0; k < alt->bNumEndpoints; k++) {
                        const struct libusb_endpoint_descriptor *ep = &alt->endpoint[k];
                        if ((ep->bEndpointAddress & LIBUSB_ENDPOINT_IN) &&
                            (ep->bmAttributes & LIBUSB_TRANSFER_TYPE_MASK) ==
                                LIBUSB_TRANSFER_TYPE_INTERRUPT) {
                            iface = alt;
                            endpoint = ep->bEndpointAddress;
                            break;
                        }
                    }
                }
            }
            if (!iface) {
                snprintf(err, cap, "no %s interface on %s", ib_hid_kind_name(kind), selector);
            } else {
                libusb_device_handle *device;
                rc = libusb_open(selected, &device);
                if (rc == 0) {
                    result = capture(device, iface, endpoint, kind, err, cap);
                    libusb_close(device);
                }
            }
            libusb_free_config_descriptor(config);
        }
        if (rc < 0) snprintf(err, cap, "USB device %s: %s", selector, libusb_error_name(rc));
    }
    libusb_free_device_list(devices, 1);
    libusb_exit(context);
    return result;
#else
    (void)kind;
    snprintf(err, cap, "live USB HID requires a Linux build with libusb-1.0");
    return -1;
#endif
}
