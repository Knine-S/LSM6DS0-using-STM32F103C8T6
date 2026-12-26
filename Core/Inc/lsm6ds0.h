// Sameer 12/2026
#ifndef LSM6DS0_H
#define LSM6DS0_H

#include <stdint.h>

typedef struct {
    int32_t acc_mg[3];     /* X, Y, Z in milli-g */
    int32_t gyro_mdps[3];  /* X, Y, Z in milli-degrees per second */
} lsm6ds0_data_t;

/* Driver: both return 1 on success, 0 on failure */
int     lsm6ds0_init(void);
int     lsm6ds0_read(lsm6ds0_data_t *out);
uint8_t lsm6ds0_id(void);  /* last WHO_AM_I value read, 0 = no answer */

#endif /* LSM6DS0_H */