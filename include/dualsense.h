#include <windows.h>
#include <setupapi.h>
#include <hidsdi.h>
#include <stdio.h>
#include <stdint.h>

#define VENDOR_ID  0x054C
#define PRODUCT_ID 0x0CE6

typedef struct {
    HANDLE hDevice;
    int is_connected;
    int is_bluetooth;

    uint8_t raw_report[78];

    float lx, ly;
    float rx, ry;
    float l2, r2;
    float deadzone;

    uint8_t cross;
    uint8_t circle;
    uint8_t square;
    uint8_t triangle;

    uint8_t d_up;
    uint8_t d_down;
    uint8_t d_left;
    uint8_t d_right;

    uint8_t l1, r1;
    uint8_t l2_btn, r2_btn;
    uint8_t l3, r3;

    uint8_t create;
    uint8_t options;
    uint8_t ps;
    uint8_t touchpad;
    uint8_t mute;

    struct {
        uint8_t active;
        uint8_t id;
        uint16_t x;
        uint16_t y;
    } touch[2];

    int16_t gyro_x, gyro_y, gyro_z;
    int16_t accel_x, accel_y, accel_z;

    uint8_t battery_level;
    uint8_t is_charging;
} DualSenseController;

static float normalize_stick(uint8_t val, float deadzone) {
    float norm = (val - 128.0f) / 127.0f;
    if (norm > 1.0f) norm = 1.0f;
    if (norm < -1.0f) norm = -1.0f;
    return (norm > -deadzone && norm < deadzone) ? 0.0f : norm;
}

int ds_init(DualSenseController* ds) {
    if (!ds) return 0;
    ZeroMemory(ds, sizeof(DualSenseController));
    ds->hDevice = INVALID_HANDLE_VALUE;
    ds->deadzone = 0.05f;

    GUID hidGuid;
    HidD_GetHidGuid(&hidGuid);

    HDEVINFO devInfo = SetupDiGetClassDevsW(&hidGuid, NULL, NULL, DIGCF_PRESENT | DIGCF_DEVICEINTERFACE);
    if (devInfo == INVALID_HANDLE_VALUE) return 0;

    SP_DEVICE_INTERFACE_DATA ifaceData;
    ifaceData.cbSize = sizeof(SP_DEVICE_INTERFACE_DATA);

    for (DWORD i = 0; SetupDiEnumDeviceInterfaces(devInfo, NULL, &hidGuid, i, &ifaceData); i++) {
        DWORD reqSize = 0;
        SetupDiGetDeviceInterfaceDetailW(devInfo, &ifaceData, NULL, 0, &reqSize, NULL);

        PSP_DEVICE_INTERFACE_DETAIL_DATA_W detailData = (PSP_DEVICE_INTERFACE_DETAIL_DATA_W)malloc(reqSize);
        if (!detailData) continue;
        detailData->cbSize = sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W);

        if (SetupDiGetDeviceInterfaceDetailW(devInfo, &ifaceData, detailData, reqSize, NULL, NULL)) {
            HANDLE hDevice = CreateFileW(
                detailData->DevicePath,
                GENERIC_READ | GENERIC_WRITE,
                FILE_SHARE_READ | FILE_SHARE_WRITE,
                NULL, OPEN_EXISTING, 0, NULL
            );

            if (hDevice != INVALID_HANDLE_VALUE) {
                HIDD_ATTRIBUTES attrs;
                attrs.Size = sizeof(HIDD_ATTRIBUTES);
                if (HidD_GetAttributes(hDevice, &attrs) &&
                    attrs.VendorID == VENDOR_ID && attrs.ProductID == PRODUCT_ID) {
                    ds->hDevice = hDevice;
                    ds->is_connected = 1;
                    free(detailData);
                    SetupDiDestroyDeviceInfoList(devInfo);
                    return 1;
                }
                CloseHandle(hDevice);
            }
        }
        free(detailData);
    }

    SetupDiDestroyDeviceInfoList(devInfo);
    return 0;
}

int ds_update(DualSenseController* ds) {
    if (!ds || !ds->is_connected || ds->hDevice == INVALID_HANDLE_VALUE) return 0;

    DWORD bytesRead = 0;
    if (!ReadFile(ds->hDevice, ds->raw_report, sizeof(ds->raw_report), &bytesRead, NULL) || bytesRead == 0) {
        ds->is_connected = 0;
        return 0;
    }

    ds->is_bluetooth = (ds->raw_report[0] == 0x31 && bytesRead >= 78);
    const uint8_t* p = ds->is_bluetooth ? (ds->raw_report + 2) : (ds->raw_report + 1);

    ds->lx = normalize_stick(p[0], ds->deadzone);
    ds->ly = -normalize_stick(p[1], ds->deadzone);
    ds->rx = normalize_stick(p[2], ds->deadzone);
    ds->ry = -normalize_stick(p[3], ds->deadzone);
    ds->l2 = p[4] / 255.0f;
    ds->r2 = p[5] / 255.0f;

    uint8_t dpad = p[7] & 0x0F;
    ds->d_up    = (dpad == 0 || dpad == 1 || dpad == 7);
    ds->d_right = (dpad == 1 || dpad == 2 || dpad == 3);
    ds->d_down  = (dpad == 3 || dpad == 4 || dpad == 5);
    ds->d_left  = (dpad == 5 || dpad == 6 || dpad == 7);

    ds->square   = (p[7] & 0x10) != 0;
    ds->cross    = (p[7] & 0x20) != 0;
    ds->circle   = (p[7] & 0x40) != 0;
    ds->triangle = (p[7] & 0x80) != 0;

    ds->l1       = (p[8] & 0x01) != 0;
    ds->r1       = (p[8] & 0x02) != 0;
    ds->l2_btn   = (p[8] & 0x04) != 0;
    ds->r2_btn   = (p[8] & 0x08) != 0;
    ds->create   = (p[8] & 0x10) != 0;
    ds->options  = (p[8] & 0x20) != 0;
    ds->l3       = (p[8] & 0x40) != 0;
    ds->r3       = (p[8] & 0x80) != 0;

    ds->ps       = (p[9] & 0x01) != 0;
    ds->touchpad = (p[9] & 0x02) != 0;
    ds->mute     = (p[9] & 0x04) != 0;

    ds->gyro_x  = (int16_t)(p[15] | (p[16] << 8));
    ds->gyro_y  = (int16_t)(p[17] | (p[18] << 8));
    ds->gyro_z  = (int16_t)(p[19] | (p[20] << 8));
    ds->accel_x = (int16_t)(p[21] | (p[22] << 8));
    ds->accel_y = (int16_t)(p[23] | (p[24] << 8));
    ds->accel_z = (int16_t)(p[25] | (p[26] << 8));

    for (int t = 0; t < 2; t++) {
        const uint8_t* tp = &p[32 + t * 4];
        ds->touch[t].active = (tp[0] & 0x80) == 0;
        ds->touch[t].id     = tp[0] & 0x7F;
        ds->touch[t].x      = tp[1] | ((tp[2] & 0x0F) << 8);
        ds->touch[t].y      = ((tp[2] & 0xF0) >> 4) | (tp[3] << 4);
    }

    uint8_t bat = p[52];
    ds->battery_level = bat & 0x0F;
    ds->is_charging   = ((bat >> 4) == 0x01);

    return 1;
}

void ds_close(DualSenseController* ds) {
    if (!ds) return;
    if (ds->hDevice != INVALID_HANDLE_VALUE) {
        CloseHandle(ds->hDevice);
        ds->hDevice = INVALID_HANDLE_VALUE;
    }
    ds->is_connected = 0;
}
