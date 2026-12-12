#include "main.h"
#include "securec.h"

#define TEST_MODE 0   /* 0 = 真机 HID 滑动；1 = 测试 LED 闪烁 */

#if (TEST_MODE == 0)

/* Mouse HID report, wire format:
 * [report id=1][buttons][dx][dy][wheel] = 5 bytes
 */
#define HID_MOUSE_REPORT_LEN            5
#define HID_MOUSE_REPORT_ID             1
#define HID_MOUSE_BTN_LEFT              0x01

#define SWIPE_STEPS                     3
#define SWIPE_STEP                      30
#define SWIPE_STEP_DELAY_MS             25

static uint8_t g_mouse_report[HID_MOUSE_REPORT_LEN];

static void ble_mouse_send(uint8_t buttons, int8_t dx, int8_t dy)
{
    g_mouse_report[0] = HID_MOUSE_REPORT_ID;
    g_mouse_report[1] = buttons;
    g_mouse_report[2] = (uint8_t)dx;
    g_mouse_report[3] = (uint8_t)dy;
    g_mouse_report[4] = 0x00;
    errcode_t ret = ble_hiddev_keyboard_server_send_input_report_by_uuid(
                        g_mouse_report, HID_MOUSE_REPORT_LEN);
    printf("mouse btn=0x%02x dy=%d ret=%d\r\n", buttons, dy, ret);
}

static void ble_swipe(bool move_up)
{
    int8_t dy = move_up ? -(int8_t)SWIPE_STEP : (int8_t)SWIPE_STEP;

    ble_mouse_send(HID_MOUSE_BTN_LEFT, 0, 0);
    osDelay(20);
    for (uint8_t i = 0; i < SWIPE_STEPS; i++) {
        ble_mouse_send(HID_MOUSE_BTN_LEFT, 0, dy);
        osDelay(SWIPE_STEP_DELAY_MS);
    }
    ble_mouse_send(0, 0, 0);
    osDelay(20);
}

static void hid_task(void *arg)
{
    unused(arg);
    while (1) {
        ble_t *ble = get_Blefam();
        key_time_t *time = get_Key_time();
        printf("%d-%d=%d\r\n", time->end_time, time->start_time,
               time->end_time - time->start_time);

        if ((time->end_time - time->start_time <= 300) &&
            (ble->conn_state == GAP_BLE_STATE_CONNECTED)) {
            ble_swipe(false);
            uapi_gpio_toggle(LED_PIN);
        }
        if ((time->end_time - time->start_time >= 1000) &&
            (ble->conn_state == GAP_BLE_STATE_CONNECTED)) {
            ble_swipe(true);
            uapi_gpio_toggle(LED_PIN);
        }
    }
}

static void task_entry(void)
{
    led_init();
    ble_hid_server_init();

    uapi_pin_set_mode(S_MGPIO8, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(S_MGPIO8, GPIO_DIRECTION_INPUT);
    uapi_pin_set_pull(S_MGPIO8, PIN_PULL_UP);

    key_init();

    osThreadAttr_t attr = {0};
    attr.name = "hid_task";
    attr.stack_size = 0x1000;
    attr.priority = 17;

    if (osThreadNew(hid_task, NULL, &attr) == NULL) {
        printf("create hid_task failed\r\n");
    }
}

#elif (TEST_MODE == 1)

static void test_task(void *arg)
{
    unused(arg);
    while (1) {
        uapi_gpio_toggle(LED_PIN);
        printf("Test LED\r\n");
        osDelay(500);
    }
}

static void task_entry(void)
{
    led_init();

    osThreadAttr_t attr = {0};
    attr.name = "test_task";
    attr.stack_size = 0x1000;
    attr.priority = 17;

    if (osThreadNew(test_task, NULL, &attr) == NULL) {
        printf("create test_task failed\r\n");
    }
}

#else
#error "TEST_MODE must be 0 or 1"
#endif

/* Run the task_entry. */
app_run(task_entry);