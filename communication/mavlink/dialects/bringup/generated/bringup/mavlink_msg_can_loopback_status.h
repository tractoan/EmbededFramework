#pragma once
// MESSAGE CAN_LOOPBACK_STATUS PACKING

#include <stdint.h>

#define MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS 186


typedef struct __mavlink_can_loopback_status_t {
 uint32_t time_boot_ms; /*< [ms] Time since boot.*/
 uint32_t pass_count; /*<  Passed tests.*/
 uint32_t fail_count; /*<  Failed tests.*/
 uint32_t tx_frames; /*<  Test frames sent.*/
 uint32_t rx_frames; /*<  Frames received.*/
 uint32_t foreign_frames; /*<  Received frames that were not an answer to a test frame.*/
 uint32_t bitrate; /*< [bit/s] Bitrate set in the controller (0: configured outside the firmware).*/
 uint32_t tx_id; /*<  Identifier of the test frames (above 0x7FF: 29-bit).*/
 uint32_t last_rx_id; /*<  Identifier of the last received frame.*/
 uint16_t latency_ms; /*< [ms] Round-trip time of the last passed test.*/
 uint8_t result; /*<  Result of the last test.*/
 uint8_t bus_state; /*<  Controller error state.*/
 uint8_t tx_error_count; /*<  Transmit error counter (TEC).*/
 uint8_t rx_error_count; /*<  Receive error counter (REC).*/
 uint8_t flags; /*<  Status flags.*/
} mavlink_can_loopback_status_t;

#define MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS_LEN 43
#define MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS_MIN_LEN 43
#define MAVLINK_MSG_ID_186_LEN 43
#define MAVLINK_MSG_ID_186_MIN_LEN 43

#define MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS_CRC 66
#define MAVLINK_MSG_ID_186_CRC 66



#if MAVLINK_COMMAND_24BIT
#define MAVLINK_MESSAGE_INFO_CAN_LOOPBACK_STATUS { \
    186, \
    "CAN_LOOPBACK_STATUS", \
    15, \
    {  { "time_boot_ms", NULL, MAVLINK_TYPE_UINT32_T, 0, 0, offsetof(mavlink_can_loopback_status_t, time_boot_ms) }, \
         { "pass_count", NULL, MAVLINK_TYPE_UINT32_T, 0, 4, offsetof(mavlink_can_loopback_status_t, pass_count) }, \
         { "fail_count", NULL, MAVLINK_TYPE_UINT32_T, 0, 8, offsetof(mavlink_can_loopback_status_t, fail_count) }, \
         { "tx_frames", NULL, MAVLINK_TYPE_UINT32_T, 0, 12, offsetof(mavlink_can_loopback_status_t, tx_frames) }, \
         { "rx_frames", NULL, MAVLINK_TYPE_UINT32_T, 0, 16, offsetof(mavlink_can_loopback_status_t, rx_frames) }, \
         { "foreign_frames", NULL, MAVLINK_TYPE_UINT32_T, 0, 20, offsetof(mavlink_can_loopback_status_t, foreign_frames) }, \
         { "bitrate", NULL, MAVLINK_TYPE_UINT32_T, 0, 24, offsetof(mavlink_can_loopback_status_t, bitrate) }, \
         { "tx_id", NULL, MAVLINK_TYPE_UINT32_T, 0, 28, offsetof(mavlink_can_loopback_status_t, tx_id) }, \
         { "last_rx_id", NULL, MAVLINK_TYPE_UINT32_T, 0, 32, offsetof(mavlink_can_loopback_status_t, last_rx_id) }, \
         { "latency_ms", NULL, MAVLINK_TYPE_UINT16_T, 0, 36, offsetof(mavlink_can_loopback_status_t, latency_ms) }, \
         { "result", NULL, MAVLINK_TYPE_UINT8_T, 0, 38, offsetof(mavlink_can_loopback_status_t, result) }, \
         { "bus_state", NULL, MAVLINK_TYPE_UINT8_T, 0, 39, offsetof(mavlink_can_loopback_status_t, bus_state) }, \
         { "tx_error_count", NULL, MAVLINK_TYPE_UINT8_T, 0, 40, offsetof(mavlink_can_loopback_status_t, tx_error_count) }, \
         { "rx_error_count", NULL, MAVLINK_TYPE_UINT8_T, 0, 41, offsetof(mavlink_can_loopback_status_t, rx_error_count) }, \
         { "flags", NULL, MAVLINK_TYPE_UINT8_T, 0, 42, offsetof(mavlink_can_loopback_status_t, flags) }, \
         } \
}
#else
#define MAVLINK_MESSAGE_INFO_CAN_LOOPBACK_STATUS { \
    "CAN_LOOPBACK_STATUS", \
    15, \
    {  { "time_boot_ms", NULL, MAVLINK_TYPE_UINT32_T, 0, 0, offsetof(mavlink_can_loopback_status_t, time_boot_ms) }, \
         { "pass_count", NULL, MAVLINK_TYPE_UINT32_T, 0, 4, offsetof(mavlink_can_loopback_status_t, pass_count) }, \
         { "fail_count", NULL, MAVLINK_TYPE_UINT32_T, 0, 8, offsetof(mavlink_can_loopback_status_t, fail_count) }, \
         { "tx_frames", NULL, MAVLINK_TYPE_UINT32_T, 0, 12, offsetof(mavlink_can_loopback_status_t, tx_frames) }, \
         { "rx_frames", NULL, MAVLINK_TYPE_UINT32_T, 0, 16, offsetof(mavlink_can_loopback_status_t, rx_frames) }, \
         { "foreign_frames", NULL, MAVLINK_TYPE_UINT32_T, 0, 20, offsetof(mavlink_can_loopback_status_t, foreign_frames) }, \
         { "bitrate", NULL, MAVLINK_TYPE_UINT32_T, 0, 24, offsetof(mavlink_can_loopback_status_t, bitrate) }, \
         { "tx_id", NULL, MAVLINK_TYPE_UINT32_T, 0, 28, offsetof(mavlink_can_loopback_status_t, tx_id) }, \
         { "last_rx_id", NULL, MAVLINK_TYPE_UINT32_T, 0, 32, offsetof(mavlink_can_loopback_status_t, last_rx_id) }, \
         { "latency_ms", NULL, MAVLINK_TYPE_UINT16_T, 0, 36, offsetof(mavlink_can_loopback_status_t, latency_ms) }, \
         { "result", NULL, MAVLINK_TYPE_UINT8_T, 0, 38, offsetof(mavlink_can_loopback_status_t, result) }, \
         { "bus_state", NULL, MAVLINK_TYPE_UINT8_T, 0, 39, offsetof(mavlink_can_loopback_status_t, bus_state) }, \
         { "tx_error_count", NULL, MAVLINK_TYPE_UINT8_T, 0, 40, offsetof(mavlink_can_loopback_status_t, tx_error_count) }, \
         { "rx_error_count", NULL, MAVLINK_TYPE_UINT8_T, 0, 41, offsetof(mavlink_can_loopback_status_t, rx_error_count) }, \
         { "flags", NULL, MAVLINK_TYPE_UINT8_T, 0, 42, offsetof(mavlink_can_loopback_status_t, flags) }, \
         } \
}
#endif

/**
 * @brief Pack a can_loopback_status message
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param msg The MAVLink message to compress the data into
 *
 * @param time_boot_ms [ms] Time since boot.
 * @param pass_count  Passed tests.
 * @param fail_count  Failed tests.
 * @param tx_frames  Test frames sent.
 * @param rx_frames  Frames received.
 * @param foreign_frames  Received frames that were not an answer to a test frame.
 * @param bitrate [bit/s] Bitrate set in the controller (0: configured outside the firmware).
 * @param tx_id  Identifier of the test frames (above 0x7FF: 29-bit).
 * @param last_rx_id  Identifier of the last received frame.
 * @param latency_ms [ms] Round-trip time of the last passed test.
 * @param result  Result of the last test.
 * @param bus_state  Controller error state.
 * @param tx_error_count  Transmit error counter (TEC).
 * @param rx_error_count  Receive error counter (REC).
 * @param flags  Status flags.
 * @return length of the message in bytes (excluding serial stream start sign)
 */
static inline uint16_t mavlink_msg_can_loopback_status_pack(uint8_t system_id, uint8_t component_id, mavlink_message_t* msg,
                               uint32_t time_boot_ms, uint32_t pass_count, uint32_t fail_count, uint32_t tx_frames, uint32_t rx_frames, uint32_t foreign_frames, uint32_t bitrate, uint32_t tx_id, uint32_t last_rx_id, uint16_t latency_ms, uint8_t result, uint8_t bus_state, uint8_t tx_error_count, uint8_t rx_error_count, uint8_t flags)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS_LEN];
    _mav_put_uint32_t(buf, 0, time_boot_ms);
    _mav_put_uint32_t(buf, 4, pass_count);
    _mav_put_uint32_t(buf, 8, fail_count);
    _mav_put_uint32_t(buf, 12, tx_frames);
    _mav_put_uint32_t(buf, 16, rx_frames);
    _mav_put_uint32_t(buf, 20, foreign_frames);
    _mav_put_uint32_t(buf, 24, bitrate);
    _mav_put_uint32_t(buf, 28, tx_id);
    _mav_put_uint32_t(buf, 32, last_rx_id);
    _mav_put_uint16_t(buf, 36, latency_ms);
    _mav_put_uint8_t(buf, 38, result);
    _mav_put_uint8_t(buf, 39, bus_state);
    _mav_put_uint8_t(buf, 40, tx_error_count);
    _mav_put_uint8_t(buf, 41, rx_error_count);
    _mav_put_uint8_t(buf, 42, flags);

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), buf, MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS_LEN);
#else
    mavlink_can_loopback_status_t packet;
    packet.time_boot_ms = time_boot_ms;
    packet.pass_count = pass_count;
    packet.fail_count = fail_count;
    packet.tx_frames = tx_frames;
    packet.rx_frames = rx_frames;
    packet.foreign_frames = foreign_frames;
    packet.bitrate = bitrate;
    packet.tx_id = tx_id;
    packet.last_rx_id = last_rx_id;
    packet.latency_ms = latency_ms;
    packet.result = result;
    packet.bus_state = bus_state;
    packet.tx_error_count = tx_error_count;
    packet.rx_error_count = rx_error_count;
    packet.flags = flags;

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), &packet, MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS_LEN);
#endif

    msg->msgid = MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS;
    return mavlink_finalize_message(msg, system_id, component_id, MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS_MIN_LEN, MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS_LEN, MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS_CRC);
}

/**
 * @brief Pack a can_loopback_status message
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param status MAVLink status structure
 * @param msg The MAVLink message to compress the data into
 *
 * @param time_boot_ms [ms] Time since boot.
 * @param pass_count  Passed tests.
 * @param fail_count  Failed tests.
 * @param tx_frames  Test frames sent.
 * @param rx_frames  Frames received.
 * @param foreign_frames  Received frames that were not an answer to a test frame.
 * @param bitrate [bit/s] Bitrate set in the controller (0: configured outside the firmware).
 * @param tx_id  Identifier of the test frames (above 0x7FF: 29-bit).
 * @param last_rx_id  Identifier of the last received frame.
 * @param latency_ms [ms] Round-trip time of the last passed test.
 * @param result  Result of the last test.
 * @param bus_state  Controller error state.
 * @param tx_error_count  Transmit error counter (TEC).
 * @param rx_error_count  Receive error counter (REC).
 * @param flags  Status flags.
 * @return length of the message in bytes (excluding serial stream start sign)
 */
static inline uint16_t mavlink_msg_can_loopback_status_pack_status(uint8_t system_id, uint8_t component_id, mavlink_status_t *_status, mavlink_message_t* msg,
                               uint32_t time_boot_ms, uint32_t pass_count, uint32_t fail_count, uint32_t tx_frames, uint32_t rx_frames, uint32_t foreign_frames, uint32_t bitrate, uint32_t tx_id, uint32_t last_rx_id, uint16_t latency_ms, uint8_t result, uint8_t bus_state, uint8_t tx_error_count, uint8_t rx_error_count, uint8_t flags)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS_LEN];
    _mav_put_uint32_t(buf, 0, time_boot_ms);
    _mav_put_uint32_t(buf, 4, pass_count);
    _mav_put_uint32_t(buf, 8, fail_count);
    _mav_put_uint32_t(buf, 12, tx_frames);
    _mav_put_uint32_t(buf, 16, rx_frames);
    _mav_put_uint32_t(buf, 20, foreign_frames);
    _mav_put_uint32_t(buf, 24, bitrate);
    _mav_put_uint32_t(buf, 28, tx_id);
    _mav_put_uint32_t(buf, 32, last_rx_id);
    _mav_put_uint16_t(buf, 36, latency_ms);
    _mav_put_uint8_t(buf, 38, result);
    _mav_put_uint8_t(buf, 39, bus_state);
    _mav_put_uint8_t(buf, 40, tx_error_count);
    _mav_put_uint8_t(buf, 41, rx_error_count);
    _mav_put_uint8_t(buf, 42, flags);

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), buf, MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS_LEN);
#else
    mavlink_can_loopback_status_t packet;
    packet.time_boot_ms = time_boot_ms;
    packet.pass_count = pass_count;
    packet.fail_count = fail_count;
    packet.tx_frames = tx_frames;
    packet.rx_frames = rx_frames;
    packet.foreign_frames = foreign_frames;
    packet.bitrate = bitrate;
    packet.tx_id = tx_id;
    packet.last_rx_id = last_rx_id;
    packet.latency_ms = latency_ms;
    packet.result = result;
    packet.bus_state = bus_state;
    packet.tx_error_count = tx_error_count;
    packet.rx_error_count = rx_error_count;
    packet.flags = flags;

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), &packet, MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS_LEN);
#endif

    msg->msgid = MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS;
#if MAVLINK_CRC_EXTRA
    return mavlink_finalize_message_buffer(msg, system_id, component_id, _status, MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS_MIN_LEN, MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS_LEN, MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS_CRC);
#else
    return mavlink_finalize_message_buffer(msg, system_id, component_id, _status, MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS_MIN_LEN, MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS_LEN);
#endif
}

/**
 * @brief Pack a can_loopback_status message on a channel
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param chan The MAVLink channel this message will be sent over
 * @param msg The MAVLink message to compress the data into
 * @param time_boot_ms [ms] Time since boot.
 * @param pass_count  Passed tests.
 * @param fail_count  Failed tests.
 * @param tx_frames  Test frames sent.
 * @param rx_frames  Frames received.
 * @param foreign_frames  Received frames that were not an answer to a test frame.
 * @param bitrate [bit/s] Bitrate set in the controller (0: configured outside the firmware).
 * @param tx_id  Identifier of the test frames (above 0x7FF: 29-bit).
 * @param last_rx_id  Identifier of the last received frame.
 * @param latency_ms [ms] Round-trip time of the last passed test.
 * @param result  Result of the last test.
 * @param bus_state  Controller error state.
 * @param tx_error_count  Transmit error counter (TEC).
 * @param rx_error_count  Receive error counter (REC).
 * @param flags  Status flags.
 * @return length of the message in bytes (excluding serial stream start sign)
 */
static inline uint16_t mavlink_msg_can_loopback_status_pack_chan(uint8_t system_id, uint8_t component_id, uint8_t chan,
                               mavlink_message_t* msg,
                                   uint32_t time_boot_ms,uint32_t pass_count,uint32_t fail_count,uint32_t tx_frames,uint32_t rx_frames,uint32_t foreign_frames,uint32_t bitrate,uint32_t tx_id,uint32_t last_rx_id,uint16_t latency_ms,uint8_t result,uint8_t bus_state,uint8_t tx_error_count,uint8_t rx_error_count,uint8_t flags)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS_LEN];
    _mav_put_uint32_t(buf, 0, time_boot_ms);
    _mav_put_uint32_t(buf, 4, pass_count);
    _mav_put_uint32_t(buf, 8, fail_count);
    _mav_put_uint32_t(buf, 12, tx_frames);
    _mav_put_uint32_t(buf, 16, rx_frames);
    _mav_put_uint32_t(buf, 20, foreign_frames);
    _mav_put_uint32_t(buf, 24, bitrate);
    _mav_put_uint32_t(buf, 28, tx_id);
    _mav_put_uint32_t(buf, 32, last_rx_id);
    _mav_put_uint16_t(buf, 36, latency_ms);
    _mav_put_uint8_t(buf, 38, result);
    _mav_put_uint8_t(buf, 39, bus_state);
    _mav_put_uint8_t(buf, 40, tx_error_count);
    _mav_put_uint8_t(buf, 41, rx_error_count);
    _mav_put_uint8_t(buf, 42, flags);

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), buf, MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS_LEN);
#else
    mavlink_can_loopback_status_t packet;
    packet.time_boot_ms = time_boot_ms;
    packet.pass_count = pass_count;
    packet.fail_count = fail_count;
    packet.tx_frames = tx_frames;
    packet.rx_frames = rx_frames;
    packet.foreign_frames = foreign_frames;
    packet.bitrate = bitrate;
    packet.tx_id = tx_id;
    packet.last_rx_id = last_rx_id;
    packet.latency_ms = latency_ms;
    packet.result = result;
    packet.bus_state = bus_state;
    packet.tx_error_count = tx_error_count;
    packet.rx_error_count = rx_error_count;
    packet.flags = flags;

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), &packet, MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS_LEN);
#endif

    msg->msgid = MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS;
    return mavlink_finalize_message_chan(msg, system_id, component_id, chan, MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS_MIN_LEN, MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS_LEN, MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS_CRC);
}

/**
 * @brief Encode a can_loopback_status struct
 *
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param msg The MAVLink message to compress the data into
 * @param can_loopback_status C-struct to read the message contents from
 */
static inline uint16_t mavlink_msg_can_loopback_status_encode(uint8_t system_id, uint8_t component_id, mavlink_message_t* msg, const mavlink_can_loopback_status_t* can_loopback_status)
{
    return mavlink_msg_can_loopback_status_pack(system_id, component_id, msg, can_loopback_status->time_boot_ms, can_loopback_status->pass_count, can_loopback_status->fail_count, can_loopback_status->tx_frames, can_loopback_status->rx_frames, can_loopback_status->foreign_frames, can_loopback_status->bitrate, can_loopback_status->tx_id, can_loopback_status->last_rx_id, can_loopback_status->latency_ms, can_loopback_status->result, can_loopback_status->bus_state, can_loopback_status->tx_error_count, can_loopback_status->rx_error_count, can_loopback_status->flags);
}

/**
 * @brief Encode a can_loopback_status struct on a channel
 *
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param chan The MAVLink channel this message will be sent over
 * @param msg The MAVLink message to compress the data into
 * @param can_loopback_status C-struct to read the message contents from
 */
static inline uint16_t mavlink_msg_can_loopback_status_encode_chan(uint8_t system_id, uint8_t component_id, uint8_t chan, mavlink_message_t* msg, const mavlink_can_loopback_status_t* can_loopback_status)
{
    return mavlink_msg_can_loopback_status_pack_chan(system_id, component_id, chan, msg, can_loopback_status->time_boot_ms, can_loopback_status->pass_count, can_loopback_status->fail_count, can_loopback_status->tx_frames, can_loopback_status->rx_frames, can_loopback_status->foreign_frames, can_loopback_status->bitrate, can_loopback_status->tx_id, can_loopback_status->last_rx_id, can_loopback_status->latency_ms, can_loopback_status->result, can_loopback_status->bus_state, can_loopback_status->tx_error_count, can_loopback_status->rx_error_count, can_loopback_status->flags);
}

/**
 * @brief Encode a can_loopback_status struct with provided status structure
 *
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param status MAVLink status structure
 * @param msg The MAVLink message to compress the data into
 * @param can_loopback_status C-struct to read the message contents from
 */
static inline uint16_t mavlink_msg_can_loopback_status_encode_status(uint8_t system_id, uint8_t component_id, mavlink_status_t* _status, mavlink_message_t* msg, const mavlink_can_loopback_status_t* can_loopback_status)
{
    return mavlink_msg_can_loopback_status_pack_status(system_id, component_id, _status, msg,  can_loopback_status->time_boot_ms, can_loopback_status->pass_count, can_loopback_status->fail_count, can_loopback_status->tx_frames, can_loopback_status->rx_frames, can_loopback_status->foreign_frames, can_loopback_status->bitrate, can_loopback_status->tx_id, can_loopback_status->last_rx_id, can_loopback_status->latency_ms, can_loopback_status->result, can_loopback_status->bus_state, can_loopback_status->tx_error_count, can_loopback_status->rx_error_count, can_loopback_status->flags);
}

/**
 * @brief Send a can_loopback_status message
 * @param chan MAVLink channel to send the message
 *
 * @param time_boot_ms [ms] Time since boot.
 * @param pass_count  Passed tests.
 * @param fail_count  Failed tests.
 * @param tx_frames  Test frames sent.
 * @param rx_frames  Frames received.
 * @param foreign_frames  Received frames that were not an answer to a test frame.
 * @param bitrate [bit/s] Bitrate set in the controller (0: configured outside the firmware).
 * @param tx_id  Identifier of the test frames (above 0x7FF: 29-bit).
 * @param last_rx_id  Identifier of the last received frame.
 * @param latency_ms [ms] Round-trip time of the last passed test.
 * @param result  Result of the last test.
 * @param bus_state  Controller error state.
 * @param tx_error_count  Transmit error counter (TEC).
 * @param rx_error_count  Receive error counter (REC).
 * @param flags  Status flags.
 */
#ifdef MAVLINK_USE_CONVENIENCE_FUNCTIONS

static inline void mavlink_msg_can_loopback_status_send(mavlink_channel_t chan, uint32_t time_boot_ms, uint32_t pass_count, uint32_t fail_count, uint32_t tx_frames, uint32_t rx_frames, uint32_t foreign_frames, uint32_t bitrate, uint32_t tx_id, uint32_t last_rx_id, uint16_t latency_ms, uint8_t result, uint8_t bus_state, uint8_t tx_error_count, uint8_t rx_error_count, uint8_t flags)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS_LEN];
    _mav_put_uint32_t(buf, 0, time_boot_ms);
    _mav_put_uint32_t(buf, 4, pass_count);
    _mav_put_uint32_t(buf, 8, fail_count);
    _mav_put_uint32_t(buf, 12, tx_frames);
    _mav_put_uint32_t(buf, 16, rx_frames);
    _mav_put_uint32_t(buf, 20, foreign_frames);
    _mav_put_uint32_t(buf, 24, bitrate);
    _mav_put_uint32_t(buf, 28, tx_id);
    _mav_put_uint32_t(buf, 32, last_rx_id);
    _mav_put_uint16_t(buf, 36, latency_ms);
    _mav_put_uint8_t(buf, 38, result);
    _mav_put_uint8_t(buf, 39, bus_state);
    _mav_put_uint8_t(buf, 40, tx_error_count);
    _mav_put_uint8_t(buf, 41, rx_error_count);
    _mav_put_uint8_t(buf, 42, flags);

    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS, buf, MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS_MIN_LEN, MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS_LEN, MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS_CRC);
#else
    mavlink_can_loopback_status_t packet;
    packet.time_boot_ms = time_boot_ms;
    packet.pass_count = pass_count;
    packet.fail_count = fail_count;
    packet.tx_frames = tx_frames;
    packet.rx_frames = rx_frames;
    packet.foreign_frames = foreign_frames;
    packet.bitrate = bitrate;
    packet.tx_id = tx_id;
    packet.last_rx_id = last_rx_id;
    packet.latency_ms = latency_ms;
    packet.result = result;
    packet.bus_state = bus_state;
    packet.tx_error_count = tx_error_count;
    packet.rx_error_count = rx_error_count;
    packet.flags = flags;

    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS, (const char *)&packet, MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS_MIN_LEN, MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS_LEN, MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS_CRC);
#endif
}

/**
 * @brief Send a can_loopback_status message
 * @param chan MAVLink channel to send the message
 * @param struct The MAVLink struct to serialize
 */
static inline void mavlink_msg_can_loopback_status_send_struct(mavlink_channel_t chan, const mavlink_can_loopback_status_t* can_loopback_status)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    mavlink_msg_can_loopback_status_send(chan, can_loopback_status->time_boot_ms, can_loopback_status->pass_count, can_loopback_status->fail_count, can_loopback_status->tx_frames, can_loopback_status->rx_frames, can_loopback_status->foreign_frames, can_loopback_status->bitrate, can_loopback_status->tx_id, can_loopback_status->last_rx_id, can_loopback_status->latency_ms, can_loopback_status->result, can_loopback_status->bus_state, can_loopback_status->tx_error_count, can_loopback_status->rx_error_count, can_loopback_status->flags);
#else
    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS, (const char *)can_loopback_status, MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS_MIN_LEN, MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS_LEN, MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS_CRC);
#endif
}

#if MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS_LEN <= MAVLINK_MAX_PAYLOAD_LEN
/*
  This variant of _send() can be used to save stack space by reusing
  memory from the receive buffer.  The caller provides a
  mavlink_message_t which is the size of a full mavlink message. This
  is usually the receive buffer for the channel, and allows a reply to an
  incoming message with minimum stack space usage.
 */
static inline void mavlink_msg_can_loopback_status_send_buf(mavlink_message_t *msgbuf, mavlink_channel_t chan,  uint32_t time_boot_ms, uint32_t pass_count, uint32_t fail_count, uint32_t tx_frames, uint32_t rx_frames, uint32_t foreign_frames, uint32_t bitrate, uint32_t tx_id, uint32_t last_rx_id, uint16_t latency_ms, uint8_t result, uint8_t bus_state, uint8_t tx_error_count, uint8_t rx_error_count, uint8_t flags)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char *buf = (char *)msgbuf;
    _mav_put_uint32_t(buf, 0, time_boot_ms);
    _mav_put_uint32_t(buf, 4, pass_count);
    _mav_put_uint32_t(buf, 8, fail_count);
    _mav_put_uint32_t(buf, 12, tx_frames);
    _mav_put_uint32_t(buf, 16, rx_frames);
    _mav_put_uint32_t(buf, 20, foreign_frames);
    _mav_put_uint32_t(buf, 24, bitrate);
    _mav_put_uint32_t(buf, 28, tx_id);
    _mav_put_uint32_t(buf, 32, last_rx_id);
    _mav_put_uint16_t(buf, 36, latency_ms);
    _mav_put_uint8_t(buf, 38, result);
    _mav_put_uint8_t(buf, 39, bus_state);
    _mav_put_uint8_t(buf, 40, tx_error_count);
    _mav_put_uint8_t(buf, 41, rx_error_count);
    _mav_put_uint8_t(buf, 42, flags);

    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS, buf, MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS_MIN_LEN, MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS_LEN, MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS_CRC);
#else
    mavlink_can_loopback_status_t *packet = (mavlink_can_loopback_status_t *)msgbuf;
    packet->time_boot_ms = time_boot_ms;
    packet->pass_count = pass_count;
    packet->fail_count = fail_count;
    packet->tx_frames = tx_frames;
    packet->rx_frames = rx_frames;
    packet->foreign_frames = foreign_frames;
    packet->bitrate = bitrate;
    packet->tx_id = tx_id;
    packet->last_rx_id = last_rx_id;
    packet->latency_ms = latency_ms;
    packet->result = result;
    packet->bus_state = bus_state;
    packet->tx_error_count = tx_error_count;
    packet->rx_error_count = rx_error_count;
    packet->flags = flags;

    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS, (const char *)packet, MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS_MIN_LEN, MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS_LEN, MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS_CRC);
#endif
}
#endif

#endif

// MESSAGE CAN_LOOPBACK_STATUS UNPACKING


/**
 * @brief Get field time_boot_ms from can_loopback_status message
 *
 * @return [ms] Time since boot.
 */
static inline uint32_t mavlink_msg_can_loopback_status_get_time_boot_ms(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint32_t(msg,  0);
}

/**
 * @brief Get field pass_count from can_loopback_status message
 *
 * @return  Passed tests.
 */
static inline uint32_t mavlink_msg_can_loopback_status_get_pass_count(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint32_t(msg,  4);
}

/**
 * @brief Get field fail_count from can_loopback_status message
 *
 * @return  Failed tests.
 */
static inline uint32_t mavlink_msg_can_loopback_status_get_fail_count(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint32_t(msg,  8);
}

/**
 * @brief Get field tx_frames from can_loopback_status message
 *
 * @return  Test frames sent.
 */
static inline uint32_t mavlink_msg_can_loopback_status_get_tx_frames(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint32_t(msg,  12);
}

/**
 * @brief Get field rx_frames from can_loopback_status message
 *
 * @return  Frames received.
 */
static inline uint32_t mavlink_msg_can_loopback_status_get_rx_frames(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint32_t(msg,  16);
}

/**
 * @brief Get field foreign_frames from can_loopback_status message
 *
 * @return  Received frames that were not an answer to a test frame.
 */
static inline uint32_t mavlink_msg_can_loopback_status_get_foreign_frames(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint32_t(msg,  20);
}

/**
 * @brief Get field bitrate from can_loopback_status message
 *
 * @return [bit/s] Bitrate set in the controller (0: configured outside the firmware).
 */
static inline uint32_t mavlink_msg_can_loopback_status_get_bitrate(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint32_t(msg,  24);
}

/**
 * @brief Get field tx_id from can_loopback_status message
 *
 * @return  Identifier of the test frames (above 0x7FF: 29-bit).
 */
static inline uint32_t mavlink_msg_can_loopback_status_get_tx_id(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint32_t(msg,  28);
}

/**
 * @brief Get field last_rx_id from can_loopback_status message
 *
 * @return  Identifier of the last received frame.
 */
static inline uint32_t mavlink_msg_can_loopback_status_get_last_rx_id(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint32_t(msg,  32);
}

/**
 * @brief Get field latency_ms from can_loopback_status message
 *
 * @return [ms] Round-trip time of the last passed test.
 */
static inline uint16_t mavlink_msg_can_loopback_status_get_latency_ms(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint16_t(msg,  36);
}

/**
 * @brief Get field result from can_loopback_status message
 *
 * @return  Result of the last test.
 */
static inline uint8_t mavlink_msg_can_loopback_status_get_result(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  38);
}

/**
 * @brief Get field bus_state from can_loopback_status message
 *
 * @return  Controller error state.
 */
static inline uint8_t mavlink_msg_can_loopback_status_get_bus_state(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  39);
}

/**
 * @brief Get field tx_error_count from can_loopback_status message
 *
 * @return  Transmit error counter (TEC).
 */
static inline uint8_t mavlink_msg_can_loopback_status_get_tx_error_count(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  40);
}

/**
 * @brief Get field rx_error_count from can_loopback_status message
 *
 * @return  Receive error counter (REC).
 */
static inline uint8_t mavlink_msg_can_loopback_status_get_rx_error_count(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  41);
}

/**
 * @brief Get field flags from can_loopback_status message
 *
 * @return  Status flags.
 */
static inline uint8_t mavlink_msg_can_loopback_status_get_flags(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  42);
}

/**
 * @brief Decode a can_loopback_status message into a struct
 *
 * @param msg The message to decode
 * @param can_loopback_status C-struct to decode the message contents into
 */
static inline void mavlink_msg_can_loopback_status_decode(const mavlink_message_t* msg, mavlink_can_loopback_status_t* can_loopback_status)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    can_loopback_status->time_boot_ms = mavlink_msg_can_loopback_status_get_time_boot_ms(msg);
    can_loopback_status->pass_count = mavlink_msg_can_loopback_status_get_pass_count(msg);
    can_loopback_status->fail_count = mavlink_msg_can_loopback_status_get_fail_count(msg);
    can_loopback_status->tx_frames = mavlink_msg_can_loopback_status_get_tx_frames(msg);
    can_loopback_status->rx_frames = mavlink_msg_can_loopback_status_get_rx_frames(msg);
    can_loopback_status->foreign_frames = mavlink_msg_can_loopback_status_get_foreign_frames(msg);
    can_loopback_status->bitrate = mavlink_msg_can_loopback_status_get_bitrate(msg);
    can_loopback_status->tx_id = mavlink_msg_can_loopback_status_get_tx_id(msg);
    can_loopback_status->last_rx_id = mavlink_msg_can_loopback_status_get_last_rx_id(msg);
    can_loopback_status->latency_ms = mavlink_msg_can_loopback_status_get_latency_ms(msg);
    can_loopback_status->result = mavlink_msg_can_loopback_status_get_result(msg);
    can_loopback_status->bus_state = mavlink_msg_can_loopback_status_get_bus_state(msg);
    can_loopback_status->tx_error_count = mavlink_msg_can_loopback_status_get_tx_error_count(msg);
    can_loopback_status->rx_error_count = mavlink_msg_can_loopback_status_get_rx_error_count(msg);
    can_loopback_status->flags = mavlink_msg_can_loopback_status_get_flags(msg);
#else
        uint8_t len = msg->len < MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS_LEN? msg->len : MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS_LEN;
        memset(can_loopback_status, 0, MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS_LEN);
    memcpy(can_loopback_status, _MAV_PAYLOAD(msg), len);
#endif
}
