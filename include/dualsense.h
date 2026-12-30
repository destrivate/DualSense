#pragma once

#include <windows.h>
#include <setupapi.h>
#include <hidsdi.h>
#include <stdio.h>
#include <stdint.h>

#define VENDOR_ID  0x054C
#define PRODUCT_ID 0x0CE6

#pragma pack(push, 1)

typedef struct {
    uint32_t Index : 7, NotTouching : 1, FingerX : 12, FingerY : 12;
} TouchFingerData;

typedef struct {
    TouchFingerData Finger[2];
    uint8_t Timestamp;
} TouchData;

typedef struct {
    uint8_t LeftStickX, LeftStickY, RightStickX, RightStickY, TriggerLeft, TriggerRight, SeqNo;
    uint8_t DPad : 4, ButtonSquare : 1, ButtonCross : 1, ButtonCircle : 1, ButtonTriangle : 1;
    uint8_t ButtonL1 : 1, ButtonR1 : 1, ButtonL2 : 1, ButtonR2 : 1, ButtonCreate : 1, ButtonOptions : 1, ButtonL3 : 1, ButtonR3 : 1;
    uint8_t ButtonHome : 1, ButtonPad : 1, ButtonMute : 1, UNK1 : 1, ButtonLeftFunction : 1, ButtonRightFunction : 1, ButtonLeftPaddle : 1, ButtonRightPaddle : 1;
    uint8_t UNK2;
    uint32_t UNK_COUNTER;
    int16_t AngularVelocityX, AngularVelocityZ, AngularVelocityY, AccelerometerX, AccelerometerY, AccelerometerZ;
    uint32_t SensorTimestamp;
    int8_t Temperature;
    TouchData TouchData;
    uint8_t TriggerRightStopLocation : 4, TriggerRightStatus : 4, TriggerLeftStopLocation : 4, TriggerLeftStatus : 4;
    uint32_t HostTimestamp;
    uint8_t TriggerRightEffect : 4, TriggerLeftEffect : 4;
    uint32_t DeviceTimeStamp;
    uint8_t PowerPercent : 4, PowerState : 4;
    uint8_t PluggedHeadphones : 1, PluggedMic : 1, MicMuted : 1, PluggedUsbData : 1, PluggedUsbPower : 1, UsbPowerOnBT : 1, DockDetect : 1, PluggedUnk : 1;
    uint8_t PluggedExternalMic : 1, HapticLowPassFilter : 1, PluggedUnk3 : 6;
    uint8_t AesCmac[8];
} USBGetStateData;

typedef struct {
    uint8_t EnableRumbleEmulation : 1, UseRumbleNotHaptics : 1, AllowRightTriggerFFB : 1, AllowLeftTriggerFFB : 1, AllowHeadphoneVolume : 1, AllowSpeakerVolume : 1, AllowMicVolume : 1, AllowAudioControl : 1;
    uint8_t AllowMuteLight : 1, AllowAudioMute : 1, AllowLedColor : 1, ResetLights : 1, AllowPlayerIndicators : 1, AllowHapticLowPassFilter : 1, AllowMotorPowerLevel : 1, AllowAudioControl2 : 1;
    uint8_t RumbleEmulationRight, RumbleEmulationLeft, VolumeHeadphones, VolumeSpeaker, VolumeMic;
    uint8_t MicSelect : 2, EchoCancelEnable : 1, NoiseCancelEnable : 1, OutputPathSelect : 2, InputPathSelect : 2;
    uint8_t MuteLightMode;
    uint8_t TouchPowerSave : 1, MotionPowerSave : 1, HapticPowerSave : 1, AudioPowerSave : 1, MicMute : 1, SpeakerMute : 1, HeadphoneMute : 1, HapticMute : 1;
    uint8_t RightTriggerFFB[11], LeftTriggerFFB[11];
    uint32_t HostTimestamp;
    uint8_t RumbleMotorPowerReduction : 4, TriggerMotorPowerReduction : 4;
    uint8_t SpeakerCompPreGain : 3, BeamformingEnable : 1, UnkAudioControl2 : 4;
    uint8_t AllowLightBrightnessChange : 1, AllowColorLightFadeAnimation : 1, EnableImprovedRumbleEmulation : 1, UseRumbleNotHaptics2 : 1, UNKBITC : 4;
    uint8_t HapticLowPassFilter : 1, UNKBIT : 7;
    uint8_t UNKBYTE, LightFadeAnimation, LightBrightness;
    uint8_t PlayerLight1 : 1, PlayerLight2 : 1, PlayerLight3 : 1, PlayerLight4 : 1, PlayerLight5 : 1, PlayerLightFade : 1, PlayerLightUNK : 2;
    uint8_t LedRed, LedGreen, LedBlue;
} SetStateData;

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

#pragma pack(pop)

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
    if (!ReadFile(ds->hDevice, ds->raw_report, sizeof(ds->raw_report), &bytesRead, NULL) || bytesRead < 64) {
        ds->is_connected = 0;
        return 0;
    }

    if (ds->raw_report[0] != 0x01) return 0;

    const USBGetStateData* in = (const USBGetStateData*)(ds->raw_report + 1);


    ds->lx = normalize_stick(in->LeftStickX, ds->deadzone);
    ds->ly = -normalize_stick(in->LeftStickY, ds->deadzone);
    ds->rx = normalize_stick(in->RightStickX, ds->deadzone);
    ds->ry = -normalize_stick(in->RightStickY, ds->deadzone);
    ds->l2 = in->TriggerLeft / 255.0f;
    ds->r2 = in->TriggerRight / 255.0f;

    ds->d_up    = (in->DPad == 0 || in->DPad == 1 || in->DPad == 7);
    ds->d_right = (in->DPad == 1 || in->DPad == 2 || in->DPad == 3);
    ds->d_down  = (in->DPad == 3 || in->DPad == 4 || in->DPad == 5);
    ds->d_left  = (in->DPad == 5 || in->DPad == 6 || in->DPad == 7);

    ds->square   = in->ButtonSquare;
    ds->cross    = in->ButtonCross;
    ds->circle   = in->ButtonCircle;
    ds->triangle = in->ButtonTriangle;

    ds->l1       = in->ButtonL1;
    ds->r1       = in->ButtonR1;
    ds->l2_btn   = in->ButtonL2;
    ds->r2_btn   = in->ButtonR2;
    ds->create   = in->ButtonCreate;
    ds->options  = in->ButtonOptions;
    ds->l3       = in->ButtonL3;
    ds->r3       = in->ButtonR3;

    ds->ps       = in->ButtonHome;
    ds->touchpad = in->ButtonPad;
    ds->mute     = in->ButtonMute;

    ds->gyro_x  = in->AngularVelocityX;
    ds->gyro_y  = in->AngularVelocityY;
    ds->gyro_z  = in->AngularVelocityZ;
    ds->accel_x = in->AccelerometerX;
    ds->accel_y = in->AccelerometerY;
    ds->accel_z = in->AccelerometerZ;

    for (int t = 0; t < 2; t++) {
        ds->touch[t].active = !in->TouchData.Finger[t].NotTouching;
        ds->touch[t].id     = in->TouchData.Finger[t].Index;
        ds->touch[t].x      = in->TouchData.Finger[t].FingerX;
        ds->touch[t].y      = in->TouchData.Finger[t].FingerY;
    }

    ds->battery_level = in->PowerPercent;
    ds->is_charging   = (in->PowerState == 0x01);

    return 1;
}

void ds_send_rumble(HANDLE hDevice, uint8_t leftMotor, uint8_t rightMotor) {
    if (hDevice == INVALID_HANDLE_VALUE) return;

    uint8_t report[48] = {0};
    report[0] = 0x02;
    SetStateData* out = (SetStateData*)(report + 1);
    out->EnableRumbleEmulation = 1;
    out->UseRumbleNotHaptics   = 1;
    out->RumbleEmulationRight  = rightMotor;
    out->RumbleEmulationLeft   = leftMotor;

    DWORD bytesWritten = 0;
    WriteFile(hDevice, report, sizeof(report), &bytesWritten, NULL);
}

void ds_send_color(HANDLE hDevice,int rl, uint8_t r, uint8_t g, uint8_t b) {
    if (hDevice == INVALID_HANDLE_VALUE) return;

    uint8_t report[48] = {0};
    report[0] = 0x02;
    SetStateData* out = (SetStateData*)(report+1);
    out->AllowLedColor = 1;
    out->ResetLights   = rl;

    out->LedRed   = r;
    out->LedGreen = g;
    out->LedBlue  = b;

    DWORD bytesWritten = 0;
    WriteFile(hDevice, report, sizeof(report), &bytesWritten, NULL);
}


void ds_close(DualSenseController* ds) {
    if (!ds) return;
    if (ds->hDevice != INVALID_HANDLE_VALUE) {
        CloseHandle(ds->hDevice);
        ds->hDevice = INVALID_HANDLE_VALUE;
    }
    ds->is_connected = 0;
}
