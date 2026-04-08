#include "can_bus.h"

#include <string.h>

#include "can.h"

#define MOTOR_PID_DEFAULT_KP           8.0f
#define MOTOR_PID_DEFAULT_KI           0.8f
#define MOTOR_PID_DEFAULT_KD           0.0f
#define MOTOR_PID_DEFAULT_MAX_OUTPUT   12000.0f
#define MOTOR_PID_DEFAULT_MAX_INTEGRAL 4000.0f
#define MOTOR_FEEDBACK_TIMEOUT_MS      50U

static moto_info_t motor_info[DJI_MOTOR_COUNT];
static motor_pid_t motor_pid[DJI_MOTOR_COUNT];
static int16_t motor_target_speed[DJI_MOTOR_COUNT];
static int16_t motor_output_current[DJI_MOTOR_COUNT];
static uint32_t motor_feedback_tick[DJI_MOTOR_COUNT];
static uint32_t motor_pid_last_tick;

static void can_filter_init_can1(void);
static uint8_t motor_index_is_valid(uint8_t motor_index);
static float clamp_float(float value, float min_value, float max_value);
static int16_t clamp_int16(int32_t value);
static int16_t motor_speed_pid_calc(uint8_t motor_index, float dt_s);

void can_bus_init(void)
{
    uint8_t i;

    memset(motor_info, 0, sizeof(motor_info));
    memset(motor_pid, 0, sizeof(motor_pid));
    memset(motor_target_speed, 0, sizeof(motor_target_speed));
    memset(motor_output_current, 0, sizeof(motor_output_current));
    memset(motor_feedback_tick, 0, sizeof(motor_feedback_tick));

    for (i = 0; i < DJI_MOTOR_COUNT; ++i)
    {
        motor_speed_pid_init(i,
                             MOTOR_PID_DEFAULT_KP,
                             MOTOR_PID_DEFAULT_KI,
                             MOTOR_PID_DEFAULT_KD,
                             MOTOR_PID_DEFAULT_MAX_OUTPUT,
                             MOTOR_PID_DEFAULT_MAX_INTEGRAL);
    }

    motor_pid_last_tick = HAL_GetTick();

    can_filter_init_can1();
    HAL_CAN_Start(&hcan1);
    HAL_CAN_ActivateNotification(&hcan1, CAN_IT_RX_FIFO0_MSG_PENDING);
}

void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *hcan)
{
    CAN_RxHeaderTypeDef rx_header;
    uint8_t rx_data[8];
    uint32_t std_id;
    uint8_t motor_index;

    if (hcan->Instance != CAN1)
    {
        return;
    }

    if (HAL_CAN_GetRxMessage(hcan, CAN_RX_FIFO0, &rx_header, rx_data) != HAL_OK)
    {
        return;
    }

    std_id = rx_header.StdId;
    if ((std_id < DJI_MOTOR_BASE_ID) || (std_id >= (DJI_MOTOR_BASE_ID + DJI_MOTOR_COUNT)))
    {
        return;
    }

    motor_index = (uint8_t)(std_id - DJI_MOTOR_BASE_ID);
    motor_info[motor_index].rotor_angle = (uint16_t)((rx_data[0] << 8) | rx_data[1]);
    motor_info[motor_index].rotor_speed = (int16_t)((rx_data[2] << 8) | rx_data[3]);
    motor_info[motor_index].torque_current = (int16_t)((rx_data[4] << 8) | rx_data[5]);
    motor_info[motor_index].temp = rx_data[6];
    motor_info[motor_index].online = 1U;
    motor_feedback_tick[motor_index] = HAL_GetTick();
}

void set_moto(uint32_t canid, int16_t current1, int16_t current2, int16_t current3, int16_t current4)
{
    CAN_TxHeaderTypeDef tx_header;
    uint8_t tx_data[8];
    uint32_t tx_mailbox;

    tx_header.StdId = canid;
    tx_header.ExtId = 0U;
    tx_header.IDE = CAN_ID_STD;
    tx_header.RTR = CAN_RTR_DATA;
    tx_header.DLC = 8U;
    tx_header.TransmitGlobalTime = DISABLE;

    tx_data[0] = (uint8_t)((current1 >> 8) & 0xFF);
    tx_data[1] = (uint8_t)(current1 & 0xFF);
    tx_data[2] = (uint8_t)((current2 >> 8) & 0xFF);
    tx_data[3] = (uint8_t)(current2 & 0xFF);
    tx_data[4] = (uint8_t)((current3 >> 8) & 0xFF);
    tx_data[5] = (uint8_t)(current3 & 0xFF);
    tx_data[6] = (uint8_t)((current4 >> 8) & 0xFF);
    tx_data[7] = (uint8_t)(current4 & 0xFF);

    HAL_CAN_AddTxMessage(&hcan1, &tx_header, tx_data, &tx_mailbox);
}

void motor_speed_pid_init(uint8_t motor_index,
                          float kp,
                          float ki,
                          float kd,
                          float max_output,
                          float max_integral)
{
    if (!motor_index_is_valid(motor_index))
    {
        return;
    }

    motor_pid[motor_index].kp = kp;
    motor_pid[motor_index].ki = ki;
    motor_pid[motor_index].kd = kd;
    motor_pid[motor_index].integral = 0.0f;
    motor_pid[motor_index].prev_error = 0.0f;
    motor_pid[motor_index].max_output = (max_output > 0.0f) ? max_output : 0.0f;
    motor_pid[motor_index].max_integral = (max_integral > 0.0f) ? max_integral : 0.0f;
}

void motor_speed_pid_reset(uint8_t motor_index)
{
    if (!motor_index_is_valid(motor_index))
    {
        return;
    }

    motor_pid[motor_index].integral = 0.0f;
    motor_pid[motor_index].prev_error = 0.0f;
    motor_output_current[motor_index] = 0;
}

void motor_set_target_speed(uint8_t motor_index, int16_t target_rpm)
{
    if (!motor_index_is_valid(motor_index))
    {
        return;
    }

    motor_target_speed[motor_index] = target_rpm;
}

void motor_speed_control_step(void)
{
    uint32_t now_tick;
    uint32_t tick_delta;
    float dt_s;
    uint8_t i;

    now_tick = HAL_GetTick();
    tick_delta = now_tick - motor_pid_last_tick;
    if (tick_delta == 0U)
    {
        tick_delta = 1U;
    }
    motor_pid_last_tick = now_tick;
    dt_s = (float)tick_delta / 1000.0f;

    for (i = 0; i < DJI_MOTOR_COUNT; ++i)
    {
        if ((motor_info[i].online == 0U) || ((now_tick - motor_feedback_tick[i]) > MOTOR_FEEDBACK_TIMEOUT_MS))
        {
            motor_info[i].online = 0U;
            motor_speed_pid_reset(i);
            continue;
        }

        motor_output_current[i] = motor_speed_pid_calc(i, dt_s);
    }

    set_moto(DJI_MOTOR_CMD_ID,
             motor_output_current[0],
             motor_output_current[1],
             motor_output_current[2],
             motor_output_current[3]);
}

const moto_info_t *get_motor_ptr(uint8_t motor_index)
{
    if (!motor_index_is_valid(motor_index))
    {
        return NULL;
    }

    return &motor_info[motor_index];
}

int16_t get_motor_target_speed(uint8_t motor_index)
{
    if (!motor_index_is_valid(motor_index))
    {
        return 0;
    }

    return motor_target_speed[motor_index];
}

int16_t get_motor_output_current(uint8_t motor_index)
{
    if (!motor_index_is_valid(motor_index))
    {
        return 0;
    }

    return motor_output_current[motor_index];
}

static void can_filter_init_can1(void)
{
    CAN_FilterTypeDef can_filter_st;

    can_filter_st.FilterActivation = ENABLE;
    can_filter_st.FilterMode = CAN_FILTERMODE_IDMASK;
    can_filter_st.FilterScale = CAN_FILTERSCALE_32BIT;
    can_filter_st.FilterIdHigh = 0x0000;
    can_filter_st.FilterIdLow = 0x0000;
    can_filter_st.FilterMaskIdHigh = 0x0000;
    can_filter_st.FilterMaskIdLow = 0x0000;
    can_filter_st.FilterBank = 0;
    can_filter_st.FilterFIFOAssignment = CAN_RX_FIFO0;
    can_filter_st.SlaveStartFilterBank = 14;

    HAL_CAN_ConfigFilter(&hcan1, &can_filter_st);
}

static uint8_t motor_index_is_valid(uint8_t motor_index)
{
    return (motor_index < DJI_MOTOR_COUNT) ? 1U : 0U;
}

static float clamp_float(float value, float min_value, float max_value)
{
    if (value < min_value)
    {
        return min_value;
    }

    if (value > max_value)
    {
        return max_value;
    }

    return value;
}

static int16_t clamp_int16(int32_t value)
{
    if (value > 32767)
    {
        return 32767;
    }

    if (value < -32768)
    {
        return -32768;
    }

    return (int16_t)value;
}

static int16_t motor_speed_pid_calc(uint8_t motor_index, float dt_s)
{
    float error;
    float derivative;
    float output;
    motor_pid_t *pid;

    pid = &motor_pid[motor_index];

    error = (float)motor_target_speed[motor_index] - (float)motor_info[motor_index].rotor_speed;

    pid->integral += error * dt_s;
    pid->integral = clamp_float(pid->integral, -pid->max_integral, pid->max_integral);

    derivative = (error - pid->prev_error) / dt_s;
    output = (pid->kp * error) + (pid->ki * pid->integral) + (pid->kd * derivative);
    output = clamp_float(output, -pid->max_output, pid->max_output);

    pid->prev_error = error;

    return clamp_int16((int32_t)output);
}
