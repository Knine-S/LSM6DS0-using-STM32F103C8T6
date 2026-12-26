// Sameer 12/2026

#include "lsm6ds0.h"
#include "main.h"
#include <stdio.h>

extern I2C_HandleTypeDef hi2c1;   /* created by CubeMX */

#define I2C_TIMEOUT_MS   100U

#define REG_WHO_AM_I     0x0F
#define REG_OUT_X_L_XL   0x28     /* same address on all supported chips */

#define ID_LSM6DS0       0x68
#define ID_LSM6DSL       0x6A
#define ID_LSM6DSO       0x6C

static uint8_t  dev_addr;         /* 7-bit I2C address */
static uint8_t  dev_id;
static uint8_t  gyro_reg;

/* ---------- I2C helpers ---------- */

static int write_reg(uint8_t reg, uint8_t val)
{
    return HAL_I2C_Mem_Write(&hi2c1, (uint16_t)(dev_addr << 1), reg,
                             I2C_MEMADD_SIZE_8BIT, &val, 1,
                             I2C_TIMEOUT_MS) == HAL_OK;
}

static int read_regs(uint8_t reg, uint8_t *buf, uint16_t len)
{
    return HAL_I2C_Mem_Read(&hi2c1, (uint16_t)(dev_addr << 1), reg,
                            I2C_MEMADD_SIZE_8BIT, buf, len,
                            I2C_TIMEOUT_MS) == HAL_OK;
}

static int16_t to_s16(const uint8_t *p)
{
    return (int16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

/* ---------- Driver ---------- */

int lsm6ds0_init(void)
{
    dev_id = 0;

    for (dev_addr = 0x6A; dev_addr <= 0x6B; dev_addr++) {
        if (!read_regs(REG_WHO_AM_I, &dev_id, 1))
            continue;

        if (dev_id == ID_LSM6DS0) {
            gyro_reg = 0x18;
            return write_reg(0x22, 0x44)    /* CTRL_REG8: BDU, auto-increment */
                && write_reg(0x10, 0x60)    /* CTRL_REG1_G: 119 Hz, 245 dps */
                && write_reg(0x20, 0x60);   /* CTRL_REG6_XL: 119 Hz, 2 g */
        }
        if (dev_id == ID_LSM6DSL || dev_id == ID_LSM6DSO) {
            gyro_reg = 0x22;
            return write_reg(0x12, 0x44)    /* CTRL3_C: BDU, auto-increment */
                && write_reg(0x10, 0x40)    /* CTRL1_XL: 104 Hz, 2 g */
                && write_reg(0x11, 0x40);   /* CTRL2_G: 104 Hz, 250 dps */
        }
    }
    return 0;
}

int lsm6ds0_read(lsm6ds0_data_t *out)
{
    uint8_t g[6], a[6];

    if (!read_regs(gyro_reg, g, 6) || !read_regs(REG_OUT_X_L_XL, a, 6))
        return 0;

    for (int i = 0; i < 3; i++) {
        out->acc_mg[i]    = (int32_t)to_s16(&a[2 * i]) * 61 / 1000;  /* 0.061 mg/LSB */
        out->gyro_mdps[i] = (int32_t)to_s16(&g[2 * i]) * 875 / 100;  /* 8.75 mdps/LSB */
    }
    return 1;
}

uint8_t lsm6ds0_id(void)
{
    return dev_id;
}

