#ifndef SIGNAL_PROCESSING_H
#define SIGNAL_PROCESSING_H

#include <stdint.h>

/**
 * Simple Moving Average filter for bandwidth smoothing
 * Reduces jitter and provides smooth gauge movement
 */
typedef struct {
  double *buffer;
  int size;
  int index;
  double sum;
  int count; /* Actual number of samples added (until buffer is full) */
} moving_average_t;

/**
 * Initialize a moving average filter
 * @param filter: pointer to moving_average_t structure
 * @param window_size: number of samples to average (e.g., 5)
 * @return: 0 on success, -1 on failure
 */
int ma_init(moving_average_t *filter, int window_size);

/**
 * Add a new sample to the moving average filter
 * @param filter: pointer to moving_average_t structure
 * @param value: new sample value
 * @return: current smoothed average
 */
double ma_update(moving_average_t *filter, double value);

/**
 * Reset the moving average filter
 * @param filter: pointer to moving_average_t structure
 */
void ma_reset(moving_average_t *filter);

/**
 * Free moving average filter resources
 * @param filter: pointer to moving_average_t structure
 */
void ma_free(moving_average_t *filter);

#endif /* SIGNAL_PROCESSING_H */
