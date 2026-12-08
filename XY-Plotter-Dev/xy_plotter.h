
#ifndef XY_PLOTTER_H
#define XY_PLOTTER_H

#include <stdbool.h>
#include <stdint.h>

// current position
extern float x_pos;
extern float y_pos;
extern bool plotter_busy;

// part locations
// green = 0, red = 1, blue = 2
extern float part_x_locations[6];
extern float part_y_locations[6];
extern float deliver_location_x;
extern float deliver_location_y;
extern float store_location_x;
extern float store_location_y;
extern float sort_location_x;
extern float sort_location_y;
extern float row_approach_location_x[3];
extern float row_approach_location_y[3];
extern bool bin_present[6];

bool motor_move_start(unsigned motor, uint32_t steps, bool direction);
void motor_timer_tick(void);
void move_steps_lower(int steps, bool direction);
void move_steps_upper(int steps, bool direction);
void cartesian_move(float x, float y);
void pick_part(int part_number);
void sort_part(int part_number);
bool home(void);
// Stop timer-driven moves and home both axes. Call from the main loop.
// Returns false if homing fails or interrupts are unavailable.
bool reset_plotter(void);

#endif
