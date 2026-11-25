#pragma once
// MESSAGE SERIAL_LOOPBACK_STATUS PACKING

#include <stdint.h>

#define MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS 181


typedef struct __mavlink_serial_loopback_status_t {
 uint32_t pass_count[12]; /*<  Passed tests per port.*/
 uint32_t fail_count[12]; /*<  Failed tests per port.*/
 uint16_t ok_mask; /*<  Bit i: last loopback test of port i passed.*/
 uint16_t tested_mask; /*<  Bit i: port i is under loopback test.*/
 uint8_t port_count; /*<  Number of valid entries.*/
 uint8_t role[12]; /*<  Role of each port.*/
 uint8_t result[12]; /*<  Last loopback result of each port.*/
} mavlink_serial_loopback_status_t;

#define MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS_LEN 125
#define MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS_MIN_LEN 125
#define MAVLINK_MSG_ID_181_LEN 125
#define MAVLINK_MSG_ID_181_MIN_LEN 125

#define MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS_CRC 131
#define MAVLINK_MSG_ID_181_CRC 131

#define MAVLINK_MSG_SERIAL_LOOPBACK_STATUS_FIELD_PASS_COUNT_LEN 12
#define MAVLINK_MSG_SERIAL_LOOPBACK_STATUS_FIELD_FAIL_COUNT_LEN 12
#define MAVLINK_MSG_SERIAL_LOOPBACK_STATUS_FIELD_ROLE_LEN 12
#define MAVLINK_MSG_SERIAL_LOOPBACK_STATUS_FIELD_RESULT_LEN 12

#if MAVLINK_COMMAND_24BIT
#define MAVLINK_MESSAGE_INFO_SERIAL_LOOPBACK_STATUS { \
    181, \
    "SERIAL_LOOPBACK_STATUS", \
    7, \
    {  { "pass_count", NULL, MAVLINK_TYPE_UINT32_T, 12, 0, offsetof(mavlink_serial_loopback_status_t, pass_count) }, \
         { "fail_count", NULL, MAVLINK_TYPE_UINT32_T, 12, 48, offsetof(mavlink_serial_loopback_status_t, fail_count) }, \
         { "ok_mask", NULL, MAVLINK_TYPE_UINT16_T, 0, 96, offsetof(mavlink_serial_loopback_status_t, ok_mask) }, \
         { "tested_mask", NULL, MAVLINK_TYPE_UINT16_T, 0, 98, offsetof(mavlink_serial_loopback_status_t, tested_mask) }, \
         { "port_count", NULL, MAVLINK_TYPE_UINT8_T, 0, 100, offsetof(mavlink_serial_loopback_status_t, port_count) }, \
         { "role", NULL, MAVLINK_TYPE_UINT8_T, 12, 101, offsetof(mavlink_serial_loopback_status_t, role) }, \
         { "result", NULL, MAVLINK_TYPE_UINT8_T, 12, 113, offsetof(mavlink_serial_loopback_status_t, result) }, \
         } \
}
#else
#define MAVLINK_MESSAGE_INFO_SERIAL_LOOPBACK_STATUS { \
    "SERIAL_LOOPBACK_STATUS", \
    7, \
    {  { "pass_count", NULL, MAVLINK_TYPE_UINT32_T, 12, 0, offsetof(mavlink_serial_loopback_status_t, pass_count) }, \
         { "fail_count", NULL, MAVLINK_TYPE_UINT32_T, 12, 48, offsetof(mavlink_serial_loopback_status_t, fail_count) }, \
         { "ok_mask", NULL, MAVLINK_TYPE_UINT16_T, 0, 96, offsetof(mavlink_serial_loopback_status_t, ok_mask) }, \
         { "tested_mask", NULL, MAVLINK_TYPE_UINT16_T, 0, 98, offsetof(mavlink_serial_loopback_status_t, tested_mask) }, \
         { "port_count", NULL, MAVLINK_TYPE_UINT8_T, 0, 100, offsetof(mavlink_serial_loopback_status_t, port_count) }, \
         { "role", NULL, MAVLINK_TYPE_UINT8_T, 12, 101, offsetof(mavlink_serial_loopback_status_t, role) }, \
         { "result", NULL, MAVLINK_TYPE_UINT8_T, 12, 113, offsetof(mavlink_serial_loopback_status_t, result) }, \
         } \
}
#endif

/**
 * @brief Pack a serial_loopback_status message
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param msg The MAVLink message to compress the data into
 *
 * @param pass_count  Passed tests per port.
 * @param fail_count  Failed tests per port.
 * @param ok_mask  Bit i: last loopback test of port i passed.
 * @param tested_mask  Bit i: port i is under loopback test.
 * @param port_count  Number of valid entries.
 * @param role  Role of each port.
 * @param result  Last loopback result of each port.
 * @return length of the message in bytes (excluding serial stream start sign)
 */
static inline uint16_t mavlink_msg_serial_loopback_status_pack(uint8_t system_id, uint8_t component_id, mavlink_message_t* msg,
                               const uint32_t *pass_count, const uint32_t *fail_count, uint16_t ok_mask, uint16_t tested_mask, uint8_t port_count, const uint8_t *role, const uint8_t *result)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS_LEN];
    _mav_put_uint16_t(buf, 96, ok_mask);
    _mav_put_uint16_t(buf, 98, tested_mask);
    _mav_put_uint8_t(buf, 100, port_count);
    _mav_put_uint32_t_array(buf, 0, pass_count, 12);
    _mav_put_uint32_t_array(buf, 48, fail_count, 12);
    _mav_put_uint8_t_array(buf, 101, role, 12);
    _mav_put_uint8_t_array(buf, 113, result, 12);
        memcpy(_MAV_PAYLOAD_NON_CONST(msg), buf, MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS_LEN);
#else
    mavlink_serial_loopback_status_t packet;
    packet.ok_mask = ok_mask;
    packet.tested_mask = tested_mask;
    packet.port_count = port_count;
    mav_array_memcpy(packet.pass_count, pass_count, sizeof(uint32_t)*12);
    mav_array_memcpy(packet.fail_count, fail_count, sizeof(uint32_t)*12);
    mav_array_memcpy(packet.role, role, sizeof(uint8_t)*12);
    mav_array_memcpy(packet.result, result, sizeof(uint8_t)*12);
        memcpy(_MAV_PAYLOAD_NON_CONST(msg), &packet, MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS_LEN);
#endif

    msg->msgid = MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS;
    return mavlink_finalize_message(msg, system_id, component_id, MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS_MIN_LEN, MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS_LEN, MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS_CRC);
}

/**
 * @brief Pack a serial_loopback_status message
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param status MAVLink status structure
 * @param msg The MAVLink message to compress the data into
 *
 * @param pass_count  Passed tests per port.
 * @param fail_count  Failed tests per port.
 * @param ok_mask  Bit i: last loopback test of port i passed.
 * @param tested_mask  Bit i: port i is under loopback test.
 * @param port_count  Number of valid entries.
 * @param role  Role of each port.
 * @param result  Last loopback result of each port.
 * @return length of the message in bytes (excluding serial stream start sign)
 */
static inline uint16_t mavlink_msg_serial_loopback_status_pack_status(uint8_t system_id, uint8_t component_id, mavlink_status_t *_status, mavlink_message_t* msg,
                               const uint32_t *pass_count, const uint32_t *fail_count, uint16_t ok_mask, uint16_t tested_mask, uint8_t port_count, const uint8_t *role, const uint8_t *result)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS_LEN];
    _mav_put_uint16_t(buf, 96, ok_mask);
    _mav_put_uint16_t(buf, 98, tested_mask);
    _mav_put_uint8_t(buf, 100, port_count);
    _mav_put_uint32_t_array(buf, 0, pass_count, 12);
    _mav_put_uint32_t_array(buf, 48, fail_count, 12);
    _mav_put_uint8_t_array(buf, 101, role, 12);
    _mav_put_uint8_t_array(buf, 113, result, 12);
        memcpy(_MAV_PAYLOAD_NON_CONST(msg), buf, MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS_LEN);
#else
    mavlink_serial_loopback_status_t packet;
    packet.ok_mask = ok_mask;
    packet.tested_mask = tested_mask;
    packet.port_count = port_count;
    mav_array_memcpy(packet.pass_count, pass_count, sizeof(uint32_t)*12);
    mav_array_memcpy(packet.fail_count, fail_count, sizeof(uint32_t)*12);
    mav_array_memcpy(packet.role, role, sizeof(uint8_t)*12);
    mav_array_memcpy(packet.result, result, sizeof(uint8_t)*12);
        memcpy(_MAV_PAYLOAD_NON_CONST(msg), &packet, MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS_LEN);
#endif

    msg->msgid = MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS;
#if MAVLINK_CRC_EXTRA
    return mavlink_finalize_message_buffer(msg, system_id, component_id, _status, MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS_MIN_LEN, MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS_LEN, MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS_CRC);
#else
    return mavlink_finalize_message_buffer(msg, system_id, component_id, _status, MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS_MIN_LEN, MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS_LEN);
#endif
}

/**
 * @brief Pack a serial_loopback_status message on a channel
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param chan The MAVLink channel this message will be sent over
 * @param msg The MAVLink message to compress the data into
 * @param pass_count  Passed tests per port.
 * @param fail_count  Failed tests per port.
 * @param ok_mask  Bit i: last loopback test of port i passed.
 * @param tested_mask  Bit i: port i is under loopback test.
 * @param port_count  Number of valid entries.
 * @param role  Role of each port.
 * @param result  Last loopback result of each port.
 * @return length of the message in bytes (excluding serial stream start sign)
 */
static inline uint16_t mavlink_msg_serial_loopback_status_pack_chan(uint8_t system_id, uint8_t component_id, uint8_t chan,
                               mavlink_message_t* msg,
                                   const uint32_t *pass_count,const uint32_t *fail_count,uint16_t ok_mask,uint16_t tested_mask,uint8_t port_count,const uint8_t *role,const uint8_t *result)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS_LEN];
    _mav_put_uint16_t(buf, 96, ok_mask);
    _mav_put_uint16_t(buf, 98, tested_mask);
    _mav_put_uint8_t(buf, 100, port_count);
    _mav_put_uint32_t_array(buf, 0, pass_count, 12);
    _mav_put_uint32_t_array(buf, 48, fail_count, 12);
    _mav_put_uint8_t_array(buf, 101, role, 12);
    _mav_put_uint8_t_array(buf, 113, result, 12);
        memcpy(_MAV_PAYLOAD_NON_CONST(msg), buf, MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS_LEN);
#else
    mavlink_serial_loopback_status_t packet;
    packet.ok_mask = ok_mask;
    packet.tested_mask = tested_mask;
    packet.port_count = port_count;
    mav_array_memcpy(packet.pass_count, pass_count, sizeof(uint32_t)*12);
    mav_array_memcpy(packet.fail_count, fail_count, sizeof(uint32_t)*12);
    mav_array_memcpy(packet.role, role, sizeof(uint8_t)*12);
    mav_array_memcpy(packet.result, result, sizeof(uint8_t)*12);
        memcpy(_MAV_PAYLOAD_NON_CONST(msg), &packet, MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS_LEN);
#endif

    msg->msgid = MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS;
    return mavlink_finalize_message_chan(msg, system_id, component_id, chan, MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS_MIN_LEN, MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS_LEN, MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS_CRC);
}

/**
 * @brief Encode a serial_loopback_status struct
 *
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param msg The MAVLink message to compress the data into
 * @param serial_loopback_status C-struct to read the message contents from
 */
static inline uint16_t mavlink_msg_serial_loopback_status_encode(uint8_t system_id, uint8_t component_id, mavlink_message_t* msg, const mavlink_serial_loopback_status_t* serial_loopback_status)
{
    return mavlink_msg_serial_loopback_status_pack(system_id, component_id, msg, serial_loopback_status->pass_count, serial_loopback_status->fail_count, serial_loopback_status->ok_mask, serial_loopback_status->tested_mask, serial_loopback_status->port_count, serial_loopback_status->role, serial_loopback_status->result);
}

/**
 * @brief Encode a serial_loopback_status struct on a channel
 *
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param chan The MAVLink channel this message will be sent over
 * @param msg The MAVLink message to compress the data into
 * @param serial_loopback_status C-struct to read the message contents from
 */
static inline uint16_t mavlink_msg_serial_loopback_status_encode_chan(uint8_t system_id, uint8_t component_id, uint8_t chan, mavlink_message_t* msg, const mavlink_serial_loopback_status_t* serial_loopback_status)
{
    return mavlink_msg_serial_loopback_status_pack_chan(system_id, component_id, chan, msg, serial_loopback_status->pass_count, serial_loopback_status->fail_count, serial_loopback_status->ok_mask, serial_loopback_status->tested_mask, serial_loopback_status->port_count, serial_loopback_status->role, serial_loopback_status->result);
}

/**
 * @brief Encode a serial_loopback_status struct with provided status structure
 *
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param status MAVLink status structure
 * @param msg The MAVLink message to compress the data into
 * @param serial_loopback_status C-struct to read the message contents from
 */
static inline uint16_t mavlink_msg_serial_loopback_status_encode_status(uint8_t system_id, uint8_t component_id, mavlink_status_t* _status, mavlink_message_t* msg, const mavlink_serial_loopback_status_t* serial_loopback_status)
{
    return mavlink_msg_serial_loopback_status_pack_status(system_id, component_id, _status, msg,  serial_loopback_status->pass_count, serial_loopback_status->fail_count, serial_loopback_status->ok_mask, serial_loopback_status->tested_mask, serial_loopback_status->port_count, serial_loopback_status->role, serial_loopback_status->result);
}

/**
 * @brief Send a serial_loopback_status message
 * @param chan MAVLink channel to send the message
 *
 * @param pass_count  Passed tests per port.
 * @param fail_count  Failed tests per port.
 * @param ok_mask  Bit i: last loopback test of port i passed.
 * @param tested_mask  Bit i: port i is under loopback test.
 * @param port_count  Number of valid entries.
 * @param role  Role of each port.
 * @param result  Last loopback result of each port.
 */
#ifdef MAVLINK_USE_CONVENIENCE_FUNCTIONS

static inline void mavlink_msg_serial_loopback_status_send(mavlink_channel_t chan, const uint32_t *pass_count, const uint32_t *fail_count, uint16_t ok_mask, uint16_t tested_mask, uint8_t port_count, const uint8_t *role, const uint8_t *result)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS_LEN];
    _mav_put_uint16_t(buf, 96, ok_mask);
    _mav_put_uint16_t(buf, 98, tested_mask);
    _mav_put_uint8_t(buf, 100, port_count);
    _mav_put_uint32_t_array(buf, 0, pass_count, 12);
    _mav_put_uint32_t_array(buf, 48, fail_count, 12);
    _mav_put_uint8_t_array(buf, 101, role, 12);
    _mav_put_uint8_t_array(buf, 113, result, 12);
    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS, buf, MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS_MIN_LEN, MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS_LEN, MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS_CRC);
#else
    mavlink_serial_loopback_status_t packet;
    packet.ok_mask = ok_mask;
    packet.tested_mask = tested_mask;
    packet.port_count = port_count;
    mav_array_memcpy(packet.pass_count, pass_count, sizeof(uint32_t)*12);
    mav_array_memcpy(packet.fail_count, fail_count, sizeof(uint32_t)*12);
    mav_array_memcpy(packet.role, role, sizeof(uint8_t)*12);
    mav_array_memcpy(packet.result, result, sizeof(uint8_t)*12);
    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS, (const char *)&packet, MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS_MIN_LEN, MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS_LEN, MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS_CRC);
#endif
}

/**
 * @brief Send a serial_loopback_status message
 * @param chan MAVLink channel to send the message
 * @param struct The MAVLink struct to serialize
 */
static inline void mavlink_msg_serial_loopback_status_send_struct(mavlink_channel_t chan, const mavlink_serial_loopback_status_t* serial_loopback_status)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    mavlink_msg_serial_loopback_status_send(chan, serial_loopback_status->pass_count, serial_loopback_status->fail_count, serial_loopback_status->ok_mask, serial_loopback_status->tested_mask, serial_loopback_status->port_count, serial_loopback_status->role, serial_loopback_status->result);
#else
    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS, (const char *)serial_loopback_status, MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS_MIN_LEN, MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS_LEN, MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS_CRC);
#endif
}

#if MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS_LEN <= MAVLINK_MAX_PAYLOAD_LEN
/*
  This variant of _send() can be used to save stack space by reusing
  memory from the receive buffer.  The caller provides a
  mavlink_message_t which is the size of a full mavlink message. This
  is usually the receive buffer for the channel, and allows a reply to an
  incoming message with minimum stack space usage.
 */
static inline void mavlink_msg_serial_loopback_status_send_buf(mavlink_message_t *msgbuf, mavlink_channel_t chan,  const uint32_t *pass_count, const uint32_t *fail_count, uint16_t ok_mask, uint16_t tested_mask, uint8_t port_count, const uint8_t *role, const uint8_t *result)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char *buf = (char *)msgbuf;
    _mav_put_uint16_t(buf, 96, ok_mask);
    _mav_put_uint16_t(buf, 98, tested_mask);
    _mav_put_uint8_t(buf, 100, port_count);
    _mav_put_uint32_t_array(buf, 0, pass_count, 12);
    _mav_put_uint32_t_array(buf, 48, fail_count, 12);
    _mav_put_uint8_t_array(buf, 101, role, 12);
    _mav_put_uint8_t_array(buf, 113, result, 12);
    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS, buf, MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS_MIN_LEN, MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS_LEN, MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS_CRC);
#else
    mavlink_serial_loopback_status_t *packet = (mavlink_serial_loopback_status_t *)msgbuf;
    packet->ok_mask = ok_mask;
    packet->tested_mask = tested_mask;
    packet->port_count = port_count;
    mav_array_memcpy(packet->pass_count, pass_count, sizeof(uint32_t)*12);
    mav_array_memcpy(packet->fail_count, fail_count, sizeof(uint32_t)*12);
    mav_array_memcpy(packet->role, role, sizeof(uint8_t)*12);
    mav_array_memcpy(packet->result, result, sizeof(uint8_t)*12);
    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS, (const char *)packet, MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS_MIN_LEN, MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS_LEN, MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS_CRC);
#endif
}
#endif

#endif

// MESSAGE SERIAL_LOOPBACK_STATUS UNPACKING


/**
 * @brief Get field pass_count from serial_loopback_status message
 *
 * @return  Passed tests per port.
 */
static inline uint16_t mavlink_msg_serial_loopback_status_get_pass_count(const mavlink_message_t* msg, uint32_t *pass_count)
{
    return _MAV_RETURN_uint32_t_array(msg, pass_count, 12,  0);
}

/**
 * @brief Get field fail_count from serial_loopback_status message
 *
 * @return  Failed tests per port.
 */
static inline uint16_t mavlink_msg_serial_loopback_status_get_fail_count(const mavlink_message_t* msg, uint32_t *fail_count)
{
    return _MAV_RETURN_uint32_t_array(msg, fail_count, 12,  48);
}

/**
 * @brief Get field ok_mask from serial_loopback_status message
 *
 * @return  Bit i: last loopback test of port i passed.
 */
static inline uint16_t mavlink_msg_serial_loopback_status_get_ok_mask(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint16_t(msg,  96);
}

/**
 * @brief Get field tested_mask from serial_loopback_status message
 *
 * @return  Bit i: port i is under loopback test.
 */
static inline uint16_t mavlink_msg_serial_loopback_status_get_tested_mask(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint16_t(msg,  98);
}

/**
 * @brief Get field port_count from serial_loopback_status message
 *
 * @return  Number of valid entries.
 */
static inline uint8_t mavlink_msg_serial_loopback_status_get_port_count(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  100);
}

/**
 * @brief Get field role from serial_loopback_status message
 *
 * @return  Role of each port.
 */
static inline uint16_t mavlink_msg_serial_loopback_status_get_role(const mavlink_message_t* msg, uint8_t *role)
{
    return _MAV_RETURN_uint8_t_array(msg, role, 12,  101);
}

/**
 * @brief Get field result from serial_loopback_status message
 *
 * @return  Last loopback result of each port.
 */
static inline uint16_t mavlink_msg_serial_loopback_status_get_result(const mavlink_message_t* msg, uint8_t *result)
{
    return _MAV_RETURN_uint8_t_array(msg, result, 12,  113);
}

/**
 * @brief Decode a serial_loopback_status message into a struct
 *
 * @param msg The message to decode
 * @param serial_loopback_status C-struct to decode the message contents into
 */
static inline void mavlink_msg_serial_loopback_status_decode(const mavlink_message_t* msg, mavlink_serial_loopback_status_t* serial_loopback_status)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    mavlink_msg_serial_loopback_status_get_pass_count(msg, serial_loopback_status->pass_count);
    mavlink_msg_serial_loopback_status_get_fail_count(msg, serial_loopback_status->fail_count);
    serial_loopback_status->ok_mask = mavlink_msg_serial_loopback_status_get_ok_mask(msg);
    serial_loopback_status->tested_mask = mavlink_msg_serial_loopback_status_get_tested_mask(msg);
    serial_loopback_status->port_count = mavlink_msg_serial_loopback_status_get_port_count(msg);
    mavlink_msg_serial_loopback_status_get_role(msg, serial_loopback_status->role);
    mavlink_msg_serial_loopback_status_get_result(msg, serial_loopback_status->result);
#else
        uint8_t len = msg->len < MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS_LEN? msg->len : MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS_LEN;
        memset(serial_loopback_status, 0, MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS_LEN);
    memcpy(serial_loopback_status, _MAV_PAYLOAD(msg), len);
#endif
}
