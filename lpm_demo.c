/*****************************************************************/ /**
* @file lpm_demo.c
* @brief
* @author harry.li@quectel.com
* @date 2025-05-7
*
* @copyright Copyright (c) 2023 Quectel Wireless Solution, Co., Ltd.
* All Rights Reserved. Quectel Wireless Solution Proprietary and Confidential.
*
* @par EDIT HISTORY FOR MODULE
* <table>
* <tr><th>Date <th>Version <th>Author <th>Description
* <tr><td>2025-05-7 <td>1.0 <td>harry.li <td> Init
* </table>
**********************************************************************/
#include "qosa_sys.h"
#include "qosa_def.h"
#include "qosa_log.h"
#include "qosa_lpm.h"
#include "qosa_event_notify.h"
#include "unirtos_app_init_registry.h"

/*===========================================================================
 *  Macro Definition
 ===========================================================================*/

#define unir_demo_log(...)                      QOSA_LOG_D(LOG_TAG, ##__VA_ARGS__)

#define CONFIG_UNIRTOS_LPM_DEMO_TASK_STACK_SIZE 4096

/*===========================================================================
 *  Variate
 ===========================================================================*/

static qosa_task_t       g_unir_lpm_demo_task = QOSA_NULL;
static qosa_lpm_config_t g_lpm_demo_sclk = {0};
static qosa_handle       lpm_handle1 = QOSA_NULL;
static qosa_handle       lpm_handle2 = QOSA_NULL;
static qosa_uint8_t      interrupt_arg = 0;
/*===========================================================================
 *  Static API Functions
 ===========================================================================*/

static int unir_lpm_notify_cb(void *user_argv, void *argv)
{
    QOSA_UNUSED(user_argv);
    QOSA_UNUSED(argv);
    qosa_lpm_sleep_event_t *event = (qosa_lpm_sleep_event_t *)argv;
    QOSA_UNUSED(event);

    unir_demo_log("reason %d ,wakeup_pin_num %d", event->reason, event->wakeup_pin_num);
    if (event->status == QOSA_LPM_SLEEP_STATUS_SLEEP)
    {
        //will sleep
    }
    else
    {
        //will wakeup
    }

    return 0;
}

void wakeuppad_0_int_cb(void *argv)
{
    uint32_t *ptr_1 = (uint32_t *)argv;
    interrupt_arg = *ptr_1;
    unir_demo_log("interrupt_arg %d\r\n", interrupt_arg);
}

/**
 * @brief The sleep in demo is added for observation purposes
 */
static void unir_lpm_demo_process(void *ctx)
{
    qosa_lpm_error_e err = QOSA_LPM_ERR_OK;
    qosa_uint8_t wakeup0_arg = 10;
    qosa_lpm_wakeup_pin_level_e level = QOSA_LPM_LEVEL_HIGH;
    qosa_event_notify_register(QOSA_EVENT_LPM_SLEEP_STATUS, unir_lpm_notify_cb, QOSA_NULL);
    // Create 2 vote handles
    qosa_lpm_app_vote_new_handle("lpm1", &lpm_handle1);
    qosa_lpm_app_vote_new_handle("lpm2", &lpm_handle2);

    err = qosa_lpm_wakeup_pin_init(87, QOSA_LPM_WAKEUP_PIN_PULL_UP, QOSA_LPM_TRIGGER_BOTH_EDGE, wakeuppad_0_int_cb, &wakeup0_arg);
    if (err != QOSA_LPM_ERR_OK)
    {
        unir_demo_log("lpm set err");
        return;
    }

    // Enable sleep mode
    qosa_memset(&g_lpm_demo_sclk, 0, sizeof(qosa_lpm_config_t));
    g_lpm_demo_sclk.lpm_mode = QOSA_LPM_MODE_ENABLE;
    g_lpm_demo_sclk.delay_time = 5000;
    g_lpm_demo_sclk.dtr_en = QOSA_LPM_DTR_ENABLE;
    g_lpm_demo_sclk.uart_en = QOSA_LPM_UART_ENABLE;
    err = qosa_lpm_config_set(&g_lpm_demo_sclk);
    if (err != QOSA_LPM_ERR_OK)
    {
        unir_demo_log("lpm set err");
        return;
    }
    // Ensure enough time to enter sleep mode, check reason if sleep doesn't occur
    qosa_task_sleep_sec(10);

    // 1. Verify multi-vote: if any one disables sleep, sleep cannot be entered
    qosa_lpm_app_vote_enable(lpm_handle1);
    qosa_lpm_app_vote_disable(lpm_handle2);
    // Should exit sleep mode at this point
    qosa_task_sleep_sec(5);
    // 2. Vote to enter sleep mode
    qosa_lpm_app_vote_enable(lpm_handle2);

    while (1)
    {
        qosa_lpm_wakeup_pin_get_level(87, &level);
        unir_demo_log("wakeup_pin_get_level %d", level);
        if (level == QOSA_LPM_LEVEL_LOW)
        {
            break;
        }
        qosa_task_sleep_sec(1);
    }
    
    // Will enter sleep mode after 5s
    qosa_task_sleep_sec(10);

    qosa_lpm_wakeup_pin_deinit(87);
    // Delete vote handles
    qosa_lpm_app_vote_del_handle(lpm_handle1);
    qosa_lpm_app_vote_del_handle(lpm_handle2);

    // Disable sleep mode
    g_lpm_demo_sclk.lpm_mode = QOSA_LPM_MODE_DISABLE;
    qosa_lpm_config_set(&g_lpm_demo_sclk);
}

/*===========================================================================
 *  Public API Functions
 ===========================================================================*/

void unir_lpm_demo_init(void)
{
    unir_demo_log("enter UniRTOS LPM DEMO !!!");
    if (g_unir_lpm_demo_task == QOSA_NULL)
    {
        qosa_task_create(&g_unir_lpm_demo_task, CONFIG_UNIRTOS_LPM_DEMO_TASK_STACK_SIZE, QOSA_PRIORITY_NORMAL, "lpm_demo", unir_lpm_demo_process, QOSA_NULL);
    }
}
UNIRTOS_APP_EXPORT(323, "lpm_demo", unir_lpm_demo_init);