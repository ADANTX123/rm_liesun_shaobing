#ifndef __CAN_BUS_H
#define __CAN_BUS_H

#include "main.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DJI_MOTOR_COUNT   4U
#define DJI_MOTOR_CMD_ID  0x200U
#define DJI_MOTOR_BASE_ID 0x201U
#define DJI_MOTOR_201     0U
#define DJI_MOTOR_202     1U
#define DJI_MOTOR_203     2U
#define DJI_MOTOR_204     3U

typedef struct
{
    uint16_t rotor_angle;
    int16_t rotor_speed;
    int16_t torque_current;
    uint8_t temp;
    uint8_t online;
} moto_info_t;

typedef struct
{
    float kp;
    float ki;
    float kd;
    float integral;
    float prev_error;
    float max_output;
    float max_integral;
} motor_pid_t;

void can_bus_init(void);
void set_moto(uint32_t canid, int16_t current1, int16_t current2, int16_t current3, int16_t current4);

void motor_speed_pid_init(uint8_t motor_index,
                          float kp,
                          float ki,
                          float kd,
                          float max_output,
                          float max_integral);
void motor_speed_pid_reset(uint8_t motor_index);
void motor_set_target_speed(uint8_t motor_index, int16_t target_rpm);
void motor_speed_control_step(void);

const moto_info_t *get_motor_ptr(uint8_t motor_index);
int16_t get_motor_target_speed(uint8_t motor_index);
int16_t get_motor_output_current(uint8_t motor_index);

#ifdef __cplusplus
}
#endif

#endif /* __CAN_BUS_H */
