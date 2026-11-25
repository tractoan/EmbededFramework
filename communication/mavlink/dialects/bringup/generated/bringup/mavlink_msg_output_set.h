#pragma once
// MESSAGE OUTPUT_SET PACKING

#include <stdint.h>

#define MAVLINK_MSG_ID_OUTPUT_SET 183


typedef struct __mavlink_output_set_t {
 uint32_t mask; /*<  Outputs to change.*/
 uint32_t value; /*<  New levels.*/
 uint8_t target_system; /*<  System ID.*/
 uint8_t target_component; /*<  Component ID.*/
} mavlink_output_set_t;

#define MAVLINK_MSG_ID_OUTPUT_SET_LEN 10
#define MAVLINK_MSG_ID_OUTPUT_SET_MIN_LEN 10
#define MAVLINK_MSG_ID_183_LEN 10
#define MAVLINK_MSG_ID_183_MIN_LEN 10

#define MAVLINK_MSG_ID_OUTPUT_SET_CRC 2
#define MAVLINK_MSG_ID_183_CRC 2



#if MAVLINK_COMMAND_24BIT
#define MAVLINK_MESSAGE_INFO_OUTPUT_SET { \
    183, \
    "OUTPUT_SET", \
    4, \
    {  { "mask", NULL, MAVLINK_TYPE_UINT32_T, 0, 0, offsetof(mavlink_output_set_t, mask) }, \
         { "value", NULL, MAVLINK_TYPE_UINT32_T, 0, 4, offsetof(mavlink_output_set_t, value) }, \
         { "target_system", NULL, MAVLINK_TYPE_UINT8_T, 0, 8, offsetof(mavlink_output_set_t, target_system) }, \
         { "target_component", NULL, MAVLINK_TYPE_UINT8_T, 0, 9, offsetof(mavlink_output_set_t, target_component) }, \
         } \
}
#else
#define MAVLINK_MESSAGE_INFO_OUTPUT_SET { \
    "OUTPUT_SET", \
    4, \
    {  { "mask", NULL, MAVLINK_TYPE_UINT32_T, 0, 0, offsetof(mavlink_output_set_t, mask) }, \
         { "value", NULL, MAVLINK_TYPE_UINT32_T, 0, 4, offsetof(mavlink_output_set_t, value) }, \
         { "target_system", NULL, MAVLINK_TYPE_UINT8_T, 0, 8, offsetof(mavlink_output_set_t, target_system) }, \
         { "target_component", NULL, MAVLINK_TYPE_UINT8_T, 0, 9, offsetof(mavlink_output_set_t, target_component) }, \
         } \
}
#endif

/**
 * @brief Pack a output_set message
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param msg The MAVLink message to compress the data into
 *
 * @param mask  Outputs to change.
 * @param value  New levels.
 * @param target_system  System ID.
 * @param target_component  Component ID.
 * @return length of the message in bytes (excluding serial stream start sign)
 */
static inline uint16_t mavlink_msg_output_set_pack(uint8_t system_id, uint8_t component_id, mavlink_message_t* msg,
                               uint32_t mask, uint32_t value, uint8_t target_system, uint8_t target_component)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_OUTPUT_SET_LEN];
    _mav_put_uint32_t(buf, 0, mask);
    _mav_put_uint32_t(buf, 4, value);
    _mav_put_uint8_t(buf, 8, target_system);
    _mav_put_uint8_t(buf, 9, target_component);

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), buf, MAVLINK_MSG_ID_OUTPUT_SET_LEN);
#else
    mavlink_output_set_t packet;
    packet.mask = mask;
    packet.value = value;
    packet.target_system = target_system;
    packet.target_component = target_component;

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), &packet, MAVLINK_MSG_ID_OUTPUT_SET_LEN);
#endif

    msg->msgid = MAVLINK_MSG_ID_OUTPUT_SET;
    return mavlink_finalize_message(msg, system_id, component_id, MAVLINK_MSG_ID_OUTPUT_SET_MIN_LEN, MAVLINK_MSG_ID_OUTPUT_SET_LEN, MAVLINK_MSG_ID_OUTPUT_SET_CRC);
}

/**
 * @brief Pack a output_set message
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param status MAVLink status structure
 * @param msg The MAVLink message to compress the data into
 *
 * @param mask  Outputs to change.
 * @param value  New levels.
 * @param target_system  System ID.
 * @param target_component  Component ID.
 * @return length of the message in bytes (excluding serial stream start sign)
 */
static inline uint16_t mavlink_msg_output_set_pack_status(uint8_t system_id, uint8_t component_id, mavlink_status_t *_status, mavlink_message_t* msg,
                               uint32_t mask, uint32_t value, uint8_t target_system, uint8_t target_component)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_OUTPUT_SET_LEN];
    _mav_put_uint32_t(buf, 0, mask);
    _mav_put_uint32_t(buf, 4, value);
    _mav_put_uint8_t(buf, 8, target_system);
    _mav_put_uint8_t(buf, 9, target_component);

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), buf, MAVLINK_MSG_ID_OUTPUT_SET_LEN);
#else
    mavlink_output_set_t packet;
    packet.mask = mask;
    packet.value = value;
    packet.target_system = target_system;
    packet.target_component = target_component;

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), &packet, MAVLINK_MSG_ID_OUTPUT_SET_LEN);
#endif

    msg->msgid = MAVLINK_MSG_ID_OUTPUT_SET;
#if MAVLINK_CRC_EXTRA
    return mavlink_finalize_message_buffer(msg, system_id, component_id, _status, MAVLINK_MSG_ID_OUTPUT_SET_MIN_LEN, MAVLINK_MSG_ID_OUTPUT_SET_LEN, MAVLINK_MSG_ID_OUTPUT_SET_CRC);
#else
    return mavlink_finalize_message_buffer(msg, system_id, component_id, _status, MAVLINK_MSG_ID_OUTPUT_SET_MIN_LEN, MAVLINK_MSG_ID_OUTPUT_SET_LEN);
#endif
}

/**
 * @brief Pack a output_set message on a channel
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param chan The MAVLink channel this message will be sent over
 * @param msg The MAVLink message to compress the data into
 * @param mask  Outputs to change.
 * @param value  New levels.
 * @param target_system  System ID.
 * @param target_component  Component ID.
 * @return length of the message in bytes (excluding serial stream start sign)
 */
static inline uint16_t mavlink_msg_output_set_pack_chan(uint8_t system_id, uint8_t component_id, uint8_t chan,
                               mavlink_message_t* msg,
                                   uint32_t mask,uint32_t value,uint8_t target_system,uint8_t target_component)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_OUTPUT_SET_LEN];
    _mav_put_uint32_t(buf, 0, mask);
    _mav_put_uint32_t(buf, 4, value);
    _mav_put_uint8_t(buf, 8, target_system);
    _mav_put_uint8_t(buf, 9, target_component);

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), buf, MAVLINK_MSG_ID_OUTPUT_SET_LEN);
#else
    mavlink_output_set_t packet;
    packet.mask = mask;
    packet.value = value;
    packet.target_system = target_system;
    packet.target_component = target_component;

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), &packet, MAVLINK_MSG_ID_OUTPUT_SET_LEN);
#endif

    msg->msgid = MAVLINK_MSG_ID_OUTPUT_SET;
    return mavlink_finalize_message_chan(msg, system_id, component_id, chan, MAVLINK_MSG_ID_OUTPUT_SET_MIN_LEN, MAVLINK_MSG_ID_OUTPUT_SET_LEN, MAVLINK_MSG_ID_OUTPUT_SET_CRC);
}

/**
 * @brief Encode a output_set struct
 *
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param msg The MAVLink message to compress the data into
 * @param output_set C-struct to read the message contents from
 */
static inline uint16_t mavlink_msg_output_set_encode(uint8_t system_id, uint8_t component_id, mavlink_message_t* msg, const mavlink_output_set_t* output_set)
{
    return mavlink_msg_output_set_pack(system_id, component_id, msg, output_set->mask, output_set->value, output_set->target_system, output_set->target_component);
}

/**
 * @brief Encode a output_set struct on a channel
 *
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param chan The MAVLink channel this message will be sent over
 * @param msg The MAVLink message to compress the data into
 * @param output_set C-struct to read the message contents from
 */
static inline uint16_t mavlink_msg_output_set_encode_chan(uint8_t system_id, uint8_t component_id, uint8_t chan, mavlink_message_t* msg, const mavlink_output_set_t* output_set)
{
    return mavlink_msg_output_set_pack_chan(system_id, component_id, chan, msg, output_set->mask, output_set->value, output_set->target_system, output_set->target_component);
}

/**
 * @brief Encode a output_set struct with provided status structure
 *
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param status MAVLink status structure
 * @param msg The MAVLink message to compress the data into
 * @param output_set C-struct to read the message contents from
 */
static inline uint16_t mavlink_msg_output_set_encode_status(uint8_t system_id, uint8_t component_id, mavlink_status_t* _status, mavlink_message_t* msg, const mavlink_output_set_t* output_set)
{
    return mavlink_msg_output_set_pack_status(system_id, component_id, _status, msg,  output_set->mask, output_set->value, output_set->target_system, output_set->target_component);
}

/**
 * @brief Send a output_set message
 * @param chan MAVLink channel to send the message
 *
 * @param mask  Outputs to change.
 * @param value  New levels.
 * @param target_system  System ID.
 * @param target_component  Component ID.
 */
#ifdef MAVLINK_USE_CONVENIENCE_FUNCTIONS

static inline void mavlink_msg_output_set_send(mavlink_channel_t chan, uint32_t mask, uint32_t value, uint8_t target_system, uint8_t target_component)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_OUTPUT_SET_LEN];
    _mav_put_uint32_t(buf, 0, mask);
    _mav_put_uint32_t(buf, 4, value);
    _mav_put_uint8_t(buf, 8, target_system);
    _mav_put_uint8_t(buf, 9, target_component);

    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_OUTPUT_SET, buf, MAVLINK_MSG_ID_OUTPUT_SET_MIN_LEN, MAVLINK_MSG_ID_OUTPUT_SET_LEN, MAVLINK_MSG_ID_OUTPUT_SET_CRC);
#else
    mavlink_output_set_t packet;
    packet.mask = mask;
    packet.value = value;
    packet.target_system = target_system;
    packet.target_component = target_component;

    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_OUTPUT_SET, (const char *)&packet, MAVLINK_MSG_ID_OUTPUT_SET_MIN_LEN, MAVLINK_MSG_ID_OUTPUT_SET_LEN, MAVLINK_MSG_ID_OUTPUT_SET_CRC);
#endif
}

/**
 * @brief Send a output_set message
 * @param chan MAVLink channel to send the message
 * @param struct The MAVLink struct to serialize
 */
static inline void mavlink_msg_output_set_send_struct(mavlink_channel_t chan, const mavlink_output_set_t* output_set)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    mavlink_msg_output_set_send(chan, output_set->mask, output_set->value, output_set->target_system, output_set->target_component);
#else
    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_OUTPUT_SET, (const char *)output_set, MAVLINK_MSG_ID_OUTPUT_SET_MIN_LEN, MAVLINK_MSG_ID_OUTPUT_SET_LEN, MAVLINK_MSG_ID_OUTPUT_SET_CRC);
#endif
}

#if MAVLINK_MSG_ID_OUTPUT_SET_LEN <= MAVLINK_MAX_PAYLOAD_LEN
/*
  This variant of _send() can be used to save stack space by reusing
  memory from the receive buffer.  The caller provides a
  mavlink_message_t which is the size of a full mavlink message. This
  is usually the receive buffer for the channel, and allows a reply to an
  incoming message with minimum stack space usage.
 */
static inline void mavlink_msg_output_set_send_buf(mavlink_message_t *msgbuf, mavlink_channel_t chan,  uint32_t mask, uint32_t value, uint8_t target_system, uint8_t target_component)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char *buf = (char *)msgbuf;
    _mav_put_uint32_t(buf, 0, mask);
    _mav_put_uint32_t(buf, 4, value);
    _mav_put_uint8_t(buf, 8, target_system);
    _mav_put_uint8_t(buf, 9, target_component);

    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_OUTPUT_SET, buf, MAVLINK_MSG_ID_OUTPUT_SET_MIN_LEN, MAVLINK_MSG_ID_OUTPUT_SET_LEN, MAVLINK_MSG_ID_OUTPUT_SET_CRC);
#else
    mavlink_output_set_t *packet = (mavlink_output_set_t *)msgbuf;
    packet->mask = mask;
    packet->value = value;
    packet->target_system = target_system;
    packet->target_component = target_component;

    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_OUTPUT_SET, (const char *)packet, MAVLINK_MSG_ID_OUTPUT_SET_MIN_LEN, MAVLINK_MSG_ID_OUTPUT_SET_LEN, MAVLINK_MSG_ID_OUTPUT_SET_CRC);
#endif
}
#endif

#endif

// MESSAGE OUTPUT_SET UNPACKING


/**
 * @brief Get field mask from output_set message
 *
 * @return  Outputs to change.
 */
static inline uint32_t mavlink_msg_output_set_get_mask(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint32_t(msg,  0);
}

/**
 * @brief Get field value from output_set message
 *
 * @return  New levels.
 */
static inline uint32_t mavlink_msg_output_set_get_value(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint32_t(msg,  4);
}

/**
 * @brief Get field target_system from output_set message
 *
 * @return  System ID.
 */
static inline uint8_t mavlink_msg_output_set_get_target_system(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  8);
}

/**
 * @brief Get field target_component from output_set message
 *
 * @return  Component ID.
 */
static inline uint8_t mavlink_msg_output_set_get_target_component(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  9);
}

/**
 * @brief Decode a output_set message into a struct
 *
 * @param msg The message to decode
 * @param output_set C-struct to decode the message contents into
 */
static inline void mavlink_msg_output_set_decode(const mavlink_message_t* msg, mavlink_output_set_t* output_set)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    output_set->mask = mavlink_msg_output_set_get_mask(msg);
    output_set->value = mavlink_msg_output_set_get_value(msg);
    output_set->target_system = mavlink_msg_output_set_get_target_system(msg);
    output_set->target_component = mavlink_msg_output_set_get_target_component(msg);
#else
        uint8_t len = msg->len < MAVLINK_MSG_ID_OUTPUT_SET_LEN? msg->len : MAVLINK_MSG_ID_OUTPUT_SET_LEN;
        memset(output_set, 0, MAVLINK_MSG_ID_OUTPUT_SET_LEN);
    memcpy(output_set, _MAV_PAYLOAD(msg), len);
#endif
}
