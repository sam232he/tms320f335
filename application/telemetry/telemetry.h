#ifndef TELEMETRY_H
#define TELEMETRY_H

#include <stdint.h>

/*
 * SCI-B telemetry is emitted as six independent packets per measurement
 * cycle. The receiver can use packet_index to identify each packet; a
 * missing packet does not invalidate the other packets.
 *
 * Packet indexes:
 *   0: encoder angles and signed actuator command
 *   1: gyro rates and temperature
 *   2: accelerometer values
 *   3: motor-current magnitudes in milliamps and packed drive fault status
 *   4: position references and reference rates
 *   5: velocity references and reference rates, then ResetFlag
 *
 * 16-bit payload fields are little-endian two's-complement int16. Packet 3's
 * final status byte packs Drive_Fault in bit 0 and Drive_OTW in bit 1.
 * Decode physical values as raw_value * scale; scaled values are truncated
 * toward zero.
 *
 * Packet 0: encoder angles are signed, scale 0.01 deg/count; actuator
 * commands are signed, scale 1 percent/count. Expected range is -100..100.
 * Packets 1-3: 16-bit values are signed, scale 1.
 * Packet 4: PosRef[0..1] and PosRefDot[0..1] are signed, scale 0.01 in their
 * respective units/count.
 * Packet 5: OmegaRef[0..1] and OmegaDotRef[0..1] are signed, scale 0.01 in
 * their respective units/count; ResetFlag is signed, scale 1.
 * Scaled values outside the int16 range are sent as 0xFFFF, the same bit
 * pattern as signed -1.
 * Packet 0 reports signed actuator commands, not the converted hardware PWM
 * duty. Generated ESO states and b0Prev remain omitted because those
 * generated controller directories are intentionally unchanged.
 */
#define TELEMETRY_SYNC_1                  0xAAU
#define TELEMETRY_SYNC_2                  0xBBU
#define TELEMETRY_PERIOD_MS               20UL /* 50 Hz */
#define TELEMETRY_PACKET_COUNT            6U
#define TELEMETRY_FRAME_HEADER_LEN        5U
#define TELEMETRY_MAX_PAYLOAD_LEN         10U
#define TELEMETRY_MAX_FRAME_LEN           16U
#define TELEMETRY_MAX_BATCH_LEN           (TELEMETRY_PACKET_COUNT * TELEMETRY_MAX_FRAME_LEN)

/* Frame bytes: AA BB packet_index payload_length payload[ length ] crc8
 * CRC-8/SAE-J1850 covers packet_index through the final payload byte:
 * poly=0x1D, init=0xFF, refin=false, refout=false, xorout=0xFF.
 */

void telemetry_init(void);
uint16_t telemetry_update(void);
void telemetry_capture_position_references(const double pos_ref[2],
                                           const double pos_ref_dot[2]);
void telemetry_capture_velocity_references(const double omega_ref[2],
                                           const double omega_dot_ref[2]);
void telemetry_capture_reset_flag(uint16_t reset_flag);
void telemetry_capture_actuation_command(const double actuator[2]);

#endif /* TELEMETRY_H */
