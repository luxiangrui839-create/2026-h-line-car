#ifndef APP_CONFIG_H
#define APP_CONFIG_H

/*
 * ================================================================
 *                   【主要调参区：现场优先修改】
 * ================================================================
 * 推荐顺序：电机方向/编码器方向 -> 起转死区 -> 基础速度 -> KP -> KD -> 限速。
 * 每次只改一个参数，重新编译、下载，并记录修改前后的运行现象。
 */

/* 设为 0 可进行纯传感器/OLED/编码器调试，电机始终保持停止；正常运行设为 1。 */
#define APP_ENABLE_MOTOR_OUTPUT         (1U)

/*
 * ★ 速度参数（最常调整）
 * BASE：直线基础速度；MAX：循迹输出上限；MIN：克服电机静摩擦的起转死区。
 * 必须满足：0 <= MIN <= BASE <= MAX <= 100。
 */
#define MOTOR_BASE_PWM_PERCENT         (25) /* 仅作为速度前馈标定值保留 */
#define MOTOR_MAX_PWM_PERCENT          (75) /* ★ 1~100，且必须 >= BASE */
#define MOTOR_MIN_RUN_PWM_PERCENT      (5) /* ★ 0~BASE，按电机实际起转点设置 */

/*
 * ★ 循迹 PD 参数（最常调整）
 * KP 增大：转向更积极；过大会蛇形。KD 增大：抑制摆动；过大会突然抽动。
 */
#define TRACK_KP                       (7)  /* ★ 建议 0~20；先调这个 */
#define TRACK_KD                       (10)  /* ★ 建议 0~30；KP 稳定后再调 */

/*
 * ★★★★★ 速度闭环主要参数
 * BASE：直线目标转速；KP：即时纠偏；KI：消除左右轮长期静差。
 */
#define SPEED_BASE_TARGET_RPM          (100)  /* ★★★★★ 建议首调 40~150 RPM */        //前馈PWM
#define SPEED_MAX_TARGET_RPM           (200) /* ★★★★ 必须大于 BASE */
#define SPEED_MIN_TARGET_RPM           (20)  /* ★★★ 过弯内轮最低目标转速 */
#define SPEED_FEEDFORWARD_PWM_PERCENT  (30)  /* ★★★★★ BASE RPM 对应的实测 PWM */       //前馈PWM
#define SPEED_KP_NUMERATOR             (1)   /* ★★★★★ KP=分子/分母=0.20 */
#define SPEED_KP_DENOMINATOR           (20)
#define SPEED_KI_NUMERATOR             (1)   /* ★★★★★ 每50ms积分系数=0.01 */
#define SPEED_KI_DENOMINATOR           (220)
#define SPEED_INTEGRAL_LIMIT_PERCENT   (25)  /* ★★★ 积分最大补偿量 */

/* ★ 灰度状态左右/黑白相反时才修改。 */
#define GRAY_REVERSE_ORDER             (0)  /* 0：第0位在左；1：第0位在右 */
#define GRAY_ACTIVE_LEVEL              (1U) /* 1：检测黑线；现场相反则改0 */

/* ★ 正 PWM 时车轮倒转，把对应侧 1 改为 -1。 */
#define LEFT_MOTOR_POLARITY            (1)
#define RIGHT_MOTOR_POLARITY           (1)

/* ★ 手动向前转动车轮时 RPM 应为正；符号相反则修改对应侧。 */
#define LEFT_ENCODER_SIGN              (-1)
#define RIGHT_ENCODER_SIGN             (1)

/*
 * ================================================================
 *                 【固定配置区：通常不需要修改】
 * ================================================================
 * 只有硬件规格、通信速度或 SysConfig 配置发生变化时才调整以下参数。
 */

/*
 * 主控制周期。必须与 empty.syscfg 中 CONTROL_TIMER 的 5 ms 周期一致。
 * 5 ms = 200 Hz，范围建议 2~10 ms；越小响应越快，但中断和运算负担越高。
 */
#define CONTROL_PERIOD_MS              (5U)
/* 每次只发送 OLED 的一页；必须取 CONTROL_PERIOD_MS 的整数倍。 */
#define OLED_REFRESH_MS                (15U) /* 每次刷新一页，8 页约 120 ms */
/* RPM 统计窗口目标值，建议 50~500 ms；越大越稳定，但显示响应越慢。 */
#define ENCODER_SPEED_PERIOD_MS        (50U)
/* 超过该时间没有合法鱼眼帧就停车。鱼眼约 5 ms 一帧，建议 50~200 ms。 */
#define GRAY_FRAME_TIMEOUT_MS          (100U)

/* 电机 PWM：SysConfig 已配置为 32 MHz / 1600 = 20 kHz。 */
#define MOTOR_PWM_PERIOD_COUNTS        (1600U)

/* 13 线编码器按电机轴每通道 13 PPR、减速比 28:1、A相双边沿二倍频计算。 */
#define ENCODER_PPR_MOTOR              (13L)
#define ENCODER_GEAR_RATIO             (28L)
#define ENCODER_QUADRATURE_FACTOR      (2L)
#define ENCODER_COUNTS_PER_WHEEL_REV   \
    (ENCODER_PPR_MOTOR * ENCODER_GEAR_RATIO * ENCODER_QUADRATURE_FACTOR)

/* OLED 显示限制，不改变内部计数；合法范围 1~999，当前三位数显示上限为 999。 */
#define ENCODER_DISPLAY_LIMIT_RPM      (999)

/* 常见 SSD1306 地址为 0x3C，少数模块为 0x3D。 */
#define OLED_I2C_ADDRESS               (0x3CU)

#if SPEED_KP_DENOMINATOR <= 0 || SPEED_KI_DENOMINATOR <= 0
#error "速度 PI 的分母必须大于 0"
#endif
#if SPEED_BASE_TARGET_RPM <= 0 || SPEED_MAX_TARGET_RPM <= 0
#error "速度基础目标和最大目标必须大于 0"
#endif
#if SPEED_MIN_TARGET_RPM < 0 || SPEED_MIN_TARGET_RPM > SPEED_BASE_TARGET_RPM
#error "速度最小目标必须在 0 到基础目标之间"
#endif
#if SPEED_BASE_TARGET_RPM > SPEED_MAX_TARGET_RPM
#error "速度基础目标不能大于最大目标"
#endif

#endif
