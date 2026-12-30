#include "include/dualsense.h"
#include <stdio.h>
#include <stdint.h>
#include <windows.h>

static void hide_cursor(void) {
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_CURSOR_INFO cursorInfo;
    GetConsoleCursorInfo(out, &cursorInfo);
    cursorInfo.bVisible = FALSE;
    SetConsoleCursorInfo(out, &cursorInfo);
}

static void show_cursor(void) {
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_CURSOR_INFO cursorInfo;
    GetConsoleCursorInfo(out, &cursorInfo);
    cursorInfo.bVisible = TRUE;
    SetConsoleCursorInfo(out, &cursorInfo);
}

static void reset_cursor(void) {
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    COORD pos = {0, 0};
    SetConsoleCursorPosition(out, pos);
}

int main(void) {
    DualSenseController ds;

    printf("Searching for DualSense...\n");
    if (!ds_init(&ds)) {
        printf("ERROR: DualSense not found! Check USB/BT connection.\n");
        return 1;
    }

    system("cls");
    hide_cursor();

    uint8_t prev_left = 0;
    uint8_t prev_right = 0;

    while (ds_update(&ds)) {
        reset_cursor();

        uint8_t left_motor = (uint8_t)(ds.l2 * 255.0f);
        uint8_t right_motor = (uint8_t)(ds.r2 * 255.0f);

        if (left_motor != prev_left || right_motor != prev_right) {
            ds_send_rumble(ds.hDevice, left_motor, right_motor);
            prev_left = left_motor;
            prev_right = right_motor;
        }

        printf("Connection: %-9s | Battery: %2u/10 %s\n\n",
               ds.is_bluetooth ? "Bluetooth" : "USB",
               ds.battery_level,
               ds.is_charging ? "[CHARGING]" : "          ");

        printf("[ANALOGS]\n");
        printf("  Left Stick:  X = %+6.3f | Y = %+6.3f\n", ds.lx, ds.ly);
        printf("  Right Stick: X = %+6.3f | Y = %+6.3f\n", ds.rx, ds.ry);
        printf("  Triggers:    L2 = %5.3f (%d) | R2 = %5.3f (%d)\n\n",
               ds.l2, ds.l2_btn, ds.r2, ds.r2_btn);

        printf("[BUTTONS]\n");
        printf("  Face:      Cross:%d | Circle:%d | Square:%d | Triangle:%d\n",
               ds.cross, ds.circle, ds.square, ds.triangle);
        printf("  D-Pad:     Up:%d    | Down:%d   | Left:%d   | Right:%d\n",
               ds.d_up, ds.d_down, ds.d_left, ds.d_right);
        printf("  Shoulders: L1:%d    | R1:%d     | L3:%d     | R3:%d\n",
               ds.l1, ds.r1, ds.l3, ds.r3);
        printf("  System:    PS:%d    | Create:%d | Options:%d| Touch:%d | Mute:%d\n\n",
               ds.ps, ds.create, ds.options, ds.touchpad, ds.mute);

        printf("[TOUCHPAD]\n");
        printf("  Finger 0: Active=%d | ID=%3u | X=%4u | Y=%4u\n",
               ds.touch[0].active, ds.touch[0].id, ds.touch[0].x, ds.touch[0].y);
        printf("  Finger 1: Active=%d | ID=%3u | X=%4u | Y=%4u\n\n",
               ds.touch[1].active, ds.touch[1].id, ds.touch[1].x, ds.touch[1].y);

        printf("[MOTION SENSORS]\n");
        printf("  Gyro:  X = %6d | Y = %6d | Z = %6d\n",
               ds.gyro_x, ds.gyro_y, ds.gyro_z);
        printf("  Accel: X = %6d | Y = %6d | Z = %6d\n\n",
               ds.accel_x, ds.accel_y, ds.accel_z);

        printf("\n");

        if (ds.ps) {
            break;
        }
    }

    ds_send_rumble(ds.hDevice, 0, 0);

    show_cursor();
    ds_close(&ds);
    printf("\nDisconnected cleanly.\n");
    return 0;
}
