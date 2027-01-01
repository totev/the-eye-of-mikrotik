#include "signal_processing.h"
#include <stdlib.h>
#include <string.h>

int ma_init(moving_average_t *filter, int window_size) {
  if (!filter || window_size <= 0) {
    return -1;
  }

  filter->buffer = (double *)malloc(window_size * sizeof(double));
  if (!filter->buffer) {
    return -1;
  }

  filter->size = window_size;
  filter->index = 0;
  filter->sum = 0.0;
  filter->count = 0;

  memset(filter->buffer, 0, window_size * sizeof(double));

  return 0;
}

double ma_update(moving_average_t *filter, double value) {
  if (!filter || !filter->buffer) {
    return value;
  }

  /* Subtract old value if buffer is full */
  if (filter->count == filter->size) {
    filter->sum -= filter->buffer[filter->index];
  } else {
    filter->count++;
  }

  /* Add new value */
  filter->buffer[filter->index] = value;
  filter->sum += value;
  filter->index = (filter->index + 1) % filter->size;

  /* Return average */
  return filter->sum / (double)filter->count;
}

void ma_reset(moving_average_t *filter) {
  if (!filter || !filter->buffer) {
    return;
  }

  filter->index = 0;
  filter->sum = 0.0;
  filter->count = 0;
  memset(filter->buffer, 0, filter->size * sizeof(double));
}

void ma_free(moving_average_t *filter) {
  if (!filter) {
    return;
  }

  if (filter->buffer) {
    free(filter->buffer);
    filter->buffer = NULL;
  }

  filter->size = 0;
  filter->index = 0;
  filter->sum = 0.0;
  filter->count = 0;
}
