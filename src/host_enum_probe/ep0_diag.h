#pragma once

#include <stdint.h>

/* Compact EP0 transaction snapshot for host_enum_probe diagnostics.
 * Filled from pio_usb_host.c when HOST_ENUM_PROBE_DIAG=1. */

typedef struct {
    /* SETUP phase */
    uint8_t setup_attempts;
    uint8_t setup_handshake; /* raw PID or 0 = none/invalid/timeout */
    int8_t setup_last_res;   /* 0 OK, -1 fail */

    /* DATA IN phase */
    uint8_t in_attempts;
    uint8_t in_rx_pid;
    int16_t in_rx_len; /* >=0 data bytes; -1 no start; -2 other */
    uint8_t in_expect_pid;
    int8_t in_last_res; /* 0 ok/nak/retry path, -1/-2 error path */

    /* IRQ completion */
    uint8_t irq_complete;
    uint8_t irq_error;
    uint8_t irq_stall;
    uint8_t ctrl_stage; /* setup_transfer_stage_t at irq */
    uint8_t ctrl_op;    /* control_transfer_operation_t at irq */

    uint8_t send_setup_ok; /* 1 if pio_usb_host_send_setup queued */
    uint8_t hang_point;    /* 0=none; 1=TX irq; 2=TX stall; 3=RX irq; 4=PRE irq; 5=PRE stall */
    uint32_t hang_wait_us;

    /* SETUP turnaround (TX EOP → RX ACK) — last attempt */
    uint8_t ta_tx_eop_seen;
    uint8_t ta_tx_stall_ok;
    uint8_t ta_rx_start_seen;
    uint8_t ta_rx_irq_at_arm;
    uint8_t ta_rx_irq_at_wait;
    uint8_t ta_rx_b0;
    uint8_t ta_rx_b1;
    uint8_t ta_line_at_arm; /* port_pin_status_t */
    uint8_t ta_phys_dp_arm;
    uint8_t ta_phys_dm_arm;
    uint16_t ta_eop_to_arm_us;
    uint16_t ta_arm_to_edge_us; /* us until RX_START or timeout */
    uint8_t ta_token0;
    uint8_t ta_token1;
    uint8_t ta_token2;
    uint8_t ta_token3;
    uint8_t ta_crc5;
    uint16_t ta_crc16;
} ep0_diag_t;

extern volatile ep0_diag_t g_ep0_diag;

static inline void ep0_diag_clear(void) {
    g_ep0_diag.setup_attempts = 0;
    g_ep0_diag.setup_handshake = 0;
    g_ep0_diag.setup_last_res = 0;
    g_ep0_diag.in_attempts = 0;
    g_ep0_diag.in_rx_pid = 0;
    g_ep0_diag.in_rx_len = 0;
    g_ep0_diag.in_expect_pid = 0;
    g_ep0_diag.in_last_res = 0;
    g_ep0_diag.irq_complete = 0;
    g_ep0_diag.irq_error = 0;
    g_ep0_diag.irq_stall = 0;
    g_ep0_diag.ctrl_stage = 0;
    g_ep0_diag.ctrl_op = 0;
    g_ep0_diag.send_setup_ok = 0;
    g_ep0_diag.hang_point = 0;
    g_ep0_diag.hang_wait_us = 0;
    g_ep0_diag.ta_tx_eop_seen = 0;
    g_ep0_diag.ta_tx_stall_ok = 0;
    g_ep0_diag.ta_rx_start_seen = 0;
    g_ep0_diag.ta_rx_irq_at_arm = 0;
    g_ep0_diag.ta_rx_irq_at_wait = 0;
    g_ep0_diag.ta_rx_b0 = 0;
    g_ep0_diag.ta_rx_b1 = 0;
    g_ep0_diag.ta_line_at_arm = 0;
    g_ep0_diag.ta_phys_dp_arm = 0;
    g_ep0_diag.ta_phys_dm_arm = 0;
    g_ep0_diag.ta_eop_to_arm_us = 0;
    g_ep0_diag.ta_arm_to_edge_us = 0;
    g_ep0_diag.ta_token0 = 0;
    g_ep0_diag.ta_token1 = 0;
    g_ep0_diag.ta_token2 = 0;
    g_ep0_diag.ta_token3 = 0;
    g_ep0_diag.ta_crc5 = 0;
    g_ep0_diag.ta_crc16 = 0;
}
