#include <stdint.h>

#include "telemetry.h"
#include "../../driver_interface/drive/drive_interface.h"
#include "../../driver_interface/encoder/encoder_interface.h"
#include "../../driver_interface/gpio/gpio_interface.h"
#include "../../driver_interface/gyro/gyro_interface.h"
#include "../../driver_interface/current_sensor/current_sensor_interface.h"
#include "../../driver_interface/sci/sci_interface.h"
#include "../../driver_interface/timer/timer_interface.h"

#define TELEMETRY_CRC8_INIT 0xFFU
#define TELEMETRY_CRC8_POLY 0x1DU
#define TELEMETRY_CRC8_XOROUT 0xFFU
#define TELEMETRY_ENCODER_SCALE 100.0f
#define TELEMETRY_ACTUATION_SCALE 1.0
#define TELEMETRY_REFERENCE_SCALE 100.0

#if (SCI_TX_QUEUE_CAPACITY < TELEMETRY_MAX_BATCH_LEN)
#error "SCI TX queue cannot hold one maximum telemetry batch."
#endif

static uint32_t telemetry_last_tick;
static double telemetry_position_ref[2];
static double telemetry_position_ref_dot[2];
static double telemetry_omega_ref[2];
static double telemetry_omega_dot_ref[2];
static uint16_t telemetry_reset_flag;
static double telemetry_actuation_command[2];
static uint16_t batch_counter = 0U;
static uint16_t telemetry_pending_batch[TELEMETRY_MAX_BATCH_LEN];
static uint16_t telemetry_pending_length;
static uint16_t telemetry_pending;
static uint16_t telemetry_pending_retried;

static uint16_t telemetry_crc8(const uint16_t *frame, uint16_t first,
		uint16_t count) {
	uint16_t crc;
	uint16_t i;
	uint16_t bit;

	crc = TELEMETRY_CRC8_INIT;
	for (i = 0U; i < count; i++) {
		crc ^= frame[first + i] & 0x00FFU;
		for (bit = 0U; bit < 8U; bit++) {
			if ((crc & 0x80U) != 0U) {
				crc = (uint16_t) (((crc << 1) ^ TELEMETRY_CRC8_POLY) & 0x00FFU);
			} else {
				crc = (uint16_t) ((crc << 1) & 0x00FFU);
			}
		}
	}
	return (crc ^ TELEMETRY_CRC8_XOROUT) & 0x00FFU;
}

static int16_t telemetry_scale_value(double value, double scale) {
	double scaled;

	scaled = value * scale;
	if (!((scaled >= -32768.0) && (scaled <= 32767.0))) {
		return -1;
	}

	return (int16_t) scaled;
}

static void telemetry_begin_frame(uint16_t *frame, uint16_t payload_length,
		uint16_t packet_index) {
	frame[0] = TELEMETRY_SYNC_1;
	frame[1] = TELEMETRY_SYNC_2;
	frame[2] = packet_index;
	frame[3] = batch_counter;
	frame[4] = payload_length;
}

static uint16_t telemetry_finish_frame(uint16_t *frame, uint16_t index) {
	uint16_t crc;

	crc = telemetry_crc8(frame, 2U, (uint16_t) (index - 2U));
	frame[index++] = crc;
	return index;
}
static uint16_t telemetry_build_encoder_and_actuation(uint16_t *frame,
		uint16_t packet_index) {
	uint16_t index;
	float encoder_inner;
	float encoder_outer;
	int16_t scaled_encoder_inner;
	int16_t scaled_encoder_outer;
	int16_t scaled_actuation_1;
	int16_t scaled_actuation_2;

	encoder_inner = encoder_get_data(ENC_INTERNAL);
	encoder_outer = encoder_get_data(ENC_EXTERNAL);
	scaled_encoder_inner = telemetry_scale_value(encoder_inner,
	TELEMETRY_ENCODER_SCALE);
	scaled_encoder_outer = telemetry_scale_value(encoder_outer,
	TELEMETRY_ENCODER_SCALE);
	scaled_actuation_1 = telemetry_scale_value(telemetry_actuation_command[0],
	TELEMETRY_ACTUATION_SCALE);
	scaled_actuation_2 = telemetry_scale_value(telemetry_actuation_command[1],
	TELEMETRY_ACTUATION_SCALE);


	telemetry_begin_frame(frame, 8U, packet_index);
	index = TELEMETRY_FRAME_HEADER_LEN;
	frame[index++] = (uint16_t) scaled_encoder_inner & 0x00FFU;
	frame[index++] = ((uint16_t) scaled_encoder_inner >> 8) & 0x00FFU;
	frame[index++] = (uint16_t) scaled_encoder_outer & 0x00FFU;
	frame[index++] = ((uint16_t) scaled_encoder_outer >> 8) & 0x00FFU;
	frame[index++] = (uint16_t) scaled_actuation_1 & 0x00FFU;
	frame[index++] = ((uint16_t) scaled_actuation_1 >> 8) & 0x00FFU;
	frame[index++] = (uint16_t) scaled_actuation_2 & 0x00FFU;
	frame[index++] = ((uint16_t) scaled_actuation_2 >> 8) & 0x00FFU;
	return telemetry_finish_frame(frame, index);
}

static uint16_t telemetry_build_gyro(uint16_t *frame, uint16_t packet_index) {
	uint16_t index;
	int16_t rate_x;
	int16_t rate_y;
	int16_t rate_z;
	int16_t temperature;
	const gyro_sample_t *gyro;

	gyro = gyro_get();
	if (gyro != 0) {
		rate_x = telemetry_scale_value(gyro->rate_x, 1.0);
		rate_y = telemetry_scale_value(gyro->rate_y, 1.0);
		rate_z = telemetry_scale_value(gyro->rate_z, 1.0);
		temperature = telemetry_scale_value(gyro->temperature, 1.0);
	} else {
		rate_x = 0U;
		rate_y = 0U;
		rate_z = 0U;
		temperature = 0U;
	}

	telemetry_begin_frame(frame, 8U, packet_index);
	index = TELEMETRY_FRAME_HEADER_LEN;
	frame[index++] = (uint16_t) rate_x & 0x00FFU;
	frame[index++] = ((uint16_t) rate_x >> 8) & 0x00FFU;
	frame[index++] = (uint16_t) rate_y & 0x00FFU;
	frame[index++] = ((uint16_t) rate_y >> 8) & 0x00FFU;
	frame[index++] = (uint16_t) rate_z & 0x00FFU;
	frame[index++] = ((uint16_t) rate_z >> 8) & 0x00FFU;
	frame[index++] = (uint16_t) temperature & 0x00FFU;
	frame[index++] = ((uint16_t) temperature >> 8) & 0x00FFU;
	return telemetry_finish_frame(frame, index);
}

static uint16_t telemetry_build_accel(uint16_t *frame, uint16_t packet_index) {
	uint16_t index;
	int16_t acc_x;
	int16_t acc_y;
	int16_t acc_z;
	const gyro_sample_t *gyro;

	gyro = gyro_get();
	if (gyro != 0) {
		acc_x = telemetry_scale_value(gyro->acc_x, 1.0);
		acc_y = telemetry_scale_value(gyro->acc_y, 1.0);
		acc_z = telemetry_scale_value(gyro->acc_z, 1.0);
	} else {
		acc_x = 0U;
		acc_y = 0U;
		acc_z = 0U;
	}

	telemetry_begin_frame(frame, 6U, packet_index);
	index = TELEMETRY_FRAME_HEADER_LEN;
	frame[index++] = (uint16_t) acc_x & 0x00FFU;
	frame[index++] = ((uint16_t) acc_x >> 8) & 0x00FFU;
	frame[index++] = (uint16_t) acc_y & 0x00FFU;
	frame[index++] = ((uint16_t) acc_y >> 8) & 0x00FFU;
	frame[index++] = (uint16_t) acc_z & 0x00FFU;
	frame[index++] = ((uint16_t) acc_z >> 8) & 0x00FFU;
	return telemetry_finish_frame(frame, index);
}

static uint16_t telemetry_build_motor_status(uint16_t *frame,
		uint16_t packet_index) {
	uint16_t index;
	int16_t current_1;
	int16_t current_2;
	int16_t fault_1;
	int16_t fault_2;
	uint16_t drive_fault_value;
	uint16_t drive_otw_value;
	uint16_t drive_status;

	current_1 = telemetry_scale_value(
			current_sensor_read_milliamps(CURRENT_SENSOR_1), 1.0);
	current_2 = telemetry_scale_value(
			current_sensor_read_milliamps(CURRENT_SENSOR_2), 1.0);
	fault_1 = telemetry_scale_value(
			(gpio_read(PIN_CURRENT_SENSOR_1_FAULT) == 0U) ? 1.0 : 0.0, 1.0);
	fault_2 = telemetry_scale_value(
			(gpio_read(PIN_CURRENT_SENSOR_2_FAULT) == 0U) ? 1.0 : 0.0, 1.0);
	drive_fault_value = drive_fault();
	drive_otw_value = drive_otw();
	drive_status = ((drive_fault_value != 0U) ? 0x01U : 0U)
			| ((drive_otw_value != 0U) ? 0x02U : 0U);
	telemetry_begin_frame(frame, 9U, packet_index);
	index = TELEMETRY_FRAME_HEADER_LEN;
	frame[index++] = (uint16_t) current_1 & 0x00FFU;
	frame[index++] = ((uint16_t) current_1 >> 8) & 0x00FFU;
	frame[index++] = (uint16_t) current_2 & 0x00FFU;
	frame[index++] = ((uint16_t) current_2 >> 8) & 0x00FFU;
	frame[index++] = (uint16_t) fault_1 & 0x00FFU;
	frame[index++] = 0U;
	frame[index++] = (uint16_t) fault_2 & 0x00FFU;
	frame[index++] = 0U;
	frame[index++] = drive_status;
	return telemetry_finish_frame(frame, index);
}

static uint16_t telemetry_build_position_references(uint16_t *frame,
		uint16_t packet_index) {
	uint16_t index;
	int16_t scaled[4];

	scaled[0] = telemetry_scale_value(telemetry_position_ref[0],
	TELEMETRY_REFERENCE_SCALE);
	scaled[1] = telemetry_scale_value(telemetry_position_ref[1],
	TELEMETRY_REFERENCE_SCALE);
	scaled[2] = telemetry_scale_value(telemetry_position_ref_dot[0],
	TELEMETRY_REFERENCE_SCALE);
	scaled[3] = telemetry_scale_value(telemetry_position_ref_dot[1],
	TELEMETRY_REFERENCE_SCALE);

	telemetry_begin_frame(frame, 8U, packet_index);
	index = TELEMETRY_FRAME_HEADER_LEN;
	frame[index++] = (uint16_t) scaled[0] & 0x00FFU;
	frame[index++] = ((uint16_t) scaled[0] >> 8) & 0x00FFU;
	frame[index++] = (uint16_t) scaled[1] & 0x00FFU;
	frame[index++] = ((uint16_t) scaled[1] >> 8) & 0x00FFU;
	frame[index++] = (uint16_t) scaled[2] & 0x00FFU;
	frame[index++] = ((uint16_t) scaled[2] >> 8) & 0x00FFU;
	frame[index++] = (uint16_t) scaled[3] & 0x00FFU;
	frame[index++] = ((uint16_t) scaled[3] >> 8) & 0x00FFU;
	return telemetry_finish_frame(frame, index);
}

static uint16_t telemetry_build_velocity_references(uint16_t *frame,
		uint16_t packet_index) {
	uint16_t index;
	int16_t scaled[4];
	int16_t scaled_reset_flag;

	scaled[0] = telemetry_scale_value(telemetry_omega_ref[0],
	TELEMETRY_REFERENCE_SCALE);
	scaled[1] = telemetry_scale_value(telemetry_omega_ref[1],
	TELEMETRY_REFERENCE_SCALE);
	scaled[2] = telemetry_scale_value(telemetry_omega_dot_ref[0],
	TELEMETRY_REFERENCE_SCALE);
	scaled[3] = telemetry_scale_value(telemetry_omega_dot_ref[1],
	TELEMETRY_REFERENCE_SCALE);

	telemetry_begin_frame(frame, 10U, packet_index);
	index = TELEMETRY_FRAME_HEADER_LEN;
	frame[index++] = (uint16_t) scaled[0] & 0x00FFU;
	frame[index++] = ((uint16_t) scaled[0] >> 8) & 0x00FFU;
	frame[index++] = (uint16_t) scaled[1] & 0x00FFU;
	frame[index++] = ((uint16_t) scaled[1] >> 8) & 0x00FFU;
	frame[index++] = (uint16_t) scaled[2] & 0x00FFU;
	frame[index++] = ((uint16_t) scaled[2] >> 8) & 0x00FFU;
	frame[index++] = (uint16_t) scaled[3] & 0x00FFU;
	frame[index++] = ((uint16_t) scaled[3] >> 8) & 0x00FFU;
	scaled_reset_flag = telemetry_scale_value(telemetry_reset_flag, 1.0);
	frame[index++] = (uint16_t) scaled_reset_flag & 0x00FFU;
	frame[index++] = ((uint16_t) scaled_reset_flag >> 8) & 0x00FFU;
	return telemetry_finish_frame(frame, index);
}

static uint16_t telemetry_build_packet(uint16_t *frame, uint16_t index) {
	switch (index) {
	case 0U:
		return telemetry_build_encoder_and_actuation(frame, index);
	case 1U:
		return telemetry_build_gyro(frame, index);
	case 2U:
		return telemetry_build_accel(frame, index);
	case 3U:
		return telemetry_build_motor_status(frame, index);
	case 4U:
		return telemetry_build_position_references(frame, index);
	case 5U:
		return telemetry_build_velocity_references(frame, index);
	default:
		return 0U;
	}
}

void telemetry_init(void) {
	uint16_t i;

	telemetry_last_tick = timer_tick();
	batch_counter = 0U;
	telemetry_pending_length = 0U;
	telemetry_pending = 0U;
	telemetry_pending_retried = 0U;
	for (i = 0U; i < TELEMETRY_MAX_BATCH_LEN; i++) {
		telemetry_pending_batch[i] = 0U;
	}
	for (i = 0U; i < 2U; i++) {
		telemetry_position_ref[i] = 0.0;
		telemetry_position_ref_dot[i] = 0.0;
		telemetry_omega_ref[i] = 0.0;
		telemetry_omega_dot_ref[i] = 0.0;
		telemetry_actuation_command[i] = 0.0;
	}
	telemetry_reset_flag = 0U;
}

uint16_t telemetry_update(void) {
	uint32_t now;
	uint32_t elapsed;
	uint16_t offset;
	uint16_t length;
	uint16_t i;

	now = timer_tick();
	if (telemetry_pending == 0U) {
		if ((now - telemetry_last_tick) < TELEMETRY_PERIOD_MS) {
			return 0U;
		}

		offset = 0U;
		for (i = 0U; i < TELEMETRY_PACKET_COUNT; ++i) {
			length = telemetry_build_packet(
				&telemetry_pending_batch[offset], i);
			if (length == 0U) {
				return 0U;
			}
			offset = (uint16_t)(offset + length);
		}
		telemetry_pending_length = offset;
		telemetry_pending = 1U;
	}

	if (sci_tx_bytes(SCI_B, telemetry_pending_batch,
			telemetry_pending_length) == 0U) {
		telemetry_pending_retried = 1U;
		return 0U;
	}

	elapsed = now - telemetry_last_tick;
	if ((telemetry_pending_retried != 0U)
			|| (elapsed >= (2UL * TELEMETRY_PERIOD_MS))) {
		telemetry_last_tick = now;
	} else {
		telemetry_last_tick += TELEMETRY_PERIOD_MS;
	}
	batch_counter = (uint16_t)((batch_counter + 1U) & 0x00FFU);
	telemetry_pending_length = 0U;
	telemetry_pending = 0U;
	telemetry_pending_retried = 0U;
	return 1U;
}

void telemetry_capture_position_references(const double pos_ref[2],
		const double pos_ref_dot[2]) {
	telemetry_position_ref[0] = pos_ref[0];
	telemetry_position_ref[1] = pos_ref[1];
	telemetry_position_ref_dot[0] = pos_ref_dot[0];
	telemetry_position_ref_dot[1] = pos_ref_dot[1];
}

void telemetry_capture_velocity_references(const double omega_ref[2],
		const double omega_dot_ref[2]) {
	telemetry_omega_ref[0] = omega_ref[0];
	telemetry_omega_ref[1] = omega_ref[1];
	telemetry_omega_dot_ref[0] = omega_dot_ref[0];
	telemetry_omega_dot_ref[1] = omega_dot_ref[1];
}

void telemetry_capture_reset_flag(uint16_t reset_flag) {
	telemetry_reset_flag = (reset_flag != 0U) ? 1U : 0U;
}

void telemetry_capture_actuation_command(const double actuator[2]) {
	telemetry_actuation_command[0] = actuator[0];
	telemetry_actuation_command[1] = actuator[1];
}
