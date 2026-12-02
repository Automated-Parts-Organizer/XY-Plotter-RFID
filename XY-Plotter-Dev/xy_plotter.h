#ifndef XY_PLOTTER_H
#define XY_PLOTTER_H

#include <stdbool.h>
#include <stdint.h>

// current position
extern float x_pos;
extern float y_pos;

// part locations
// green = 0, red = 1, blue = 2
extern float part_x_locations[3];
extern float part_y_locations[3];
extern float deliver_location_x;
extern float deliver_location_y;

bool motor_move_start(unsigned motor, uint32_t steps, bool direction);
void motor_timer_tick(void);
void move_steps_lower(int steps, bool direction);
void move_steps_upper(int steps, bool direction);
void cartesian_move(float x, float y);
void pick_part(int part_number);

#endif
