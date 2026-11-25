#pragma once
// MESSAGE BRINGUP_STATUS PACKING

#include <stdint.h>

#define MAVLINK_MSG_ID_BRINGUP_STATUS 180


typedef struct __mavlink_bringup_status_t {
 uint32_t time_boot_ms; /*< [ms] Time since boot.*/
 uint32_t gnss_rx_bytes; /*<  Bytes received from the GNSS port.*/
 uint32_t gnss_tx_bytes; /*<  Bytes sent to the GNSS port.*/
 uint32_t gnss_baudrate; /*< [bps] Current GNSS port baudrate.*/
 uint8_t gnss_state; /*<  GNSS receiver state.*/
 uint8_t gcs_port; /*<  Serial index used by this link (255: none).*/
 uint8_t gnss_port; /*<  Serial index reserved for the GNSS receiver (255: none).*/
 uint8_t serial_count; /*<  Number of serial ports.*/
} mavlink_bringup_status_t;

#define MAVLINK_MSG_ID_BRINGUP_STATUS_LEN 20
#define MAVLINK_MSG_ID_BRINGUP_STATUS_MIN_LEN 20
#define MAVLINK_MSG_ID_180_LEN 20
#define MAVLINK_MSG_ID_180_MIN_LEN 20

#define MAVLINK_MSG_ID_BRINGUP_STATUS_CRC 153
#define MAVLINK_MSG_ID_180_CRC 153



#if MAVLINK_COMMAND_24BIT
#define MAVLINK_MESSAGE_INFO_BRINGUP_STATUS { \
    180, \
    "BRINGUP_STATUS", \
    8, \
    {  { "time_boot_ms", NULL, MAVLINK_TYPE_UINT32_T, 0, 0, offsetof(mavlink_bringup_status_t, time_boot_ms) }, \
         { "gnss_rx_bytes", NULL, MAVLINK_TYPE_UINT32_T, 0, 4, offsetof(mavlink_bringup_status_t, gnss_rx_bytes) }, \
         { "gnss_tx_bytes", NULL, MAVLINK_TYPE_UINT32_T, 0, 8, offsetof(mavlink_bringup_status_t, gnss_tx_bytes) }, \
         { "gnss_baudrate", NULL, MAVLINK_TYPE_UINT32_T, 0, 12, offsetof(mavlink_bringup_status_t, gnss_baudrate) }, \
         { "gnss_state", NULL, MAVLINK_TYPE_UINT8_T, 0, 16, offsetof(mavlink_bringup_status_t, gnss_state) }, \
         { "gcs_port", NULL, MAVLINK_TYPE_UINT8_T, 0, 17, offsetof(mavlink_bringup_status_t, gcs_port) }, \
         { "gnss_port", NULL, MAVLINK_TYPE_UINT8_T, 0, 18, offsetof(mavlink_bringup_status_t, gnss_port) }, \
         { "serial_count", NULL, MAVLINK_TYPE_UINT8_T, 0, 19, offsetof(mavlink_bringup_status_t, serial_count) }, \
         } \
}
#else
#define MAVLINK_MESSAGE_INFO_BRINGUP_STATUS { \
    "BRINGUP_STATUS", \
    8, \
    {  { "time_boot_ms", NULL, MAVLINK_TYPE_UINT32_T, 0, 0, offsetof(mavlink_bringup_status_t, time_boot_ms) }, \
         { "gnss_rx_bytes", NULL, MAVLINK_TYPE_UINT32_T, 0, 4, offsetof(mavlink_bringup_status_t, gnss_rx_bytes) }, \
         { "gnss_tx_bytes", NULL, MAVLINK_TYPE_UINT32_T, 0, 8, offsetof(mavlink_bringup_status_t, gnss_tx_bytes) }, \
         { "gnss_baudrate", NULL, MAVLINK_TYPE_UINT32_T, 0, 12, offsetof(mavlink_bringup_status_t, gnss_baudrate) }, \
         { "gnss_state", NULL, MAVLINK_TYPE_UINT8_T, 0, 16, offsetof(mavlink_bringup_status_t, gnss_state) }, \
         { "gcs_port", NULL, MAVLINK_TYPE_UINT8_T, 0, 17, offsetof(mavlink_bringup_status_t, gcs_port) }, \
         { "gnss_port", NULL, MAVLINK_TYPE_UINT8_T, 0, 18, offsetof(mavlink_bringup_status_t, gnss_port) }, \
         { "serial_count", NULL, MAVLINK_TYPE_UINT8_T, 0, 19, offsetof(mavlink_bringup_status_t, serial_count) }, \
         } \
}
#endif

/**
 * @brief Pack a bringup_status message
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param msg The MAVLink message to compress the data into
 *
 * @param time_boot_ms [ms] Time since boot.
 * @param gnss_rx_bytes  Bytes received from the GNSS port.
 * @param gnss_tx_bytes  Bytes sent to the GNSS port.
 * @param gnss_baudrate [bps] Current GNSS port baudrate.
 * @param gnss_state  GNSS receiver state.
 * @param gcs_port  Serial index used by this link (255: none).
 * @param gnss_port  Serial index reserved for the GNSS receiver (255: none).
 * @param serial_count  Number of serial ports.
 * @return length of the message in bytes (excluding serial stream start sign)
 */
static inline uint16_t mavlink_msg_bringup_status_pack(uint8_t system_id, uint8_t component_id, mavlink_message_t* msg,
                               uint32_t time_boot_ms, uint32_t gnss_rx_bytes, uint32_t gnss_tx_bytes, uint32_t gnss_baudrate, uint8_t gnss_state, uint8_t gcs_port, uint8_t gnss_port, uint8_t serial_count)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_BRINGUP_STATUS_LEN];
    _mav_put_uint32_t(buf, 0, time_boot_ms);
    _mav_put_uint32_t(buf, 4, gnss_rx_bytes);
    _mav_put_uint32_t(buf, 8, gnss_tx_bytes);
    _mav_put_uint32_t(buf, 12, gnss_baudrate);
    _mav_put_uint8_t(buf, 16, gnss_state);
    _mav_put_uint8_t(buf, 17, gcs_port);
    _mav_put_uint8_t(buf, 18, gnss_port);
    _mav_put_uint8_t(buf, 19, serial_count);

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), buf, MAVLINK_MSG_ID_BRINGUP_STATUS_LEN);
#else
    mavlink_bringup_status_t packet;
    packet.time_boot_ms = time_boot_ms;
    packet.gnss_rx_bytes = gnss_rx_bytes;
    packet.gnss_tx_bytes = gnss_tx_bytes;
    packet.gnss_baudrate = gnss_baudrate;
    packet.gnss_state = gnss_state;
    packet.gcs_port = gcs_port;
    packet.gnss_port = gnss_port;
    packet.serial_count = serial_count;

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), &packet, MAVLINK_MSG_ID_BRINGUP_STATUS_LEN);
#endif

    msg->msgid = MAVLINK_MSG_ID_BRINGUP_STATUS;
    return mavlink_finalize_message(msg, system_id, component_id, MAVLINK_MSG_ID_BRINGUP_STATUS_MIN_LEN, MAVLINK_MSG_ID_BRINGUP_STATUS_LEN, MAVLINK_MSG_ID_BRINGUP_STATUS_CRC);
}

/**
 * @brief Pack a bringup_status message
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param status MAVLink status structure
 * @param msg The MAVLink message to compress the data into
 *
 * @param time_boot_ms [ms] Time since boot.
 * @param gnss_rx_bytes  Bytes received from the GNSS port.
 * @param gnss_tx_bytes  Bytes sent to the GNSS port.
 * @param gnss_baudrate [bps] Current GNSS port baudrate.
 * @param gnss_state  GNSS receiver state.
 * @param gcs_port  Serial index used by this link (255: none).
 * @param gnss_port  Serial index reserved for the GNSS receiver (255: none).
 * @param serial_count  Number of serial ports.
 * @return length of the message in bytes (excluding serial stream start sign)
 */
static inline uint16_t mavlink_msg_bringup_status_pack_status(uint8_t system_id, uint8_t component_id, mavlink_status_t *_status, mavlink_message_t* msg,
                               uint32_t time_boot_ms, uint32_t gnss_rx_bytes, uint32_t gnss_tx_bytes, uint32_t gnss_baudrate, uint8_t gnss_state, uint8_t gcs_port, uint8_t gnss_port, uint8_t serial_count)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_BRINGUP_STATUS_LEN];
    _mav_put_uint32_t(buf, 0, time_boot_ms);
    _mav_put_uint32_t(buf, 4, gnss_rx_bytes);
    _mav_put_uint32_t(buf, 8, gnss_tx_bytes);
    _mav_put_uint32_t(buf, 12, gnss_baudrate);
    _mav_put_uint8_t(buf, 16, gnss_state);
    _mav_put_uint8_t(buf, 17, gcs_port);
    _mav_put_uint8_t(buf, 18, gnss_port);
    _mav_put_uint8_t(buf, 19, serial_count);

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), buf, MAVLINK_MSG_ID_BRINGUP_STATUS_LEN);
#else
    mavlink_bringup_status_t packet;
    packet.time_boot_ms = time_boot_ms;
    packet.gnss_rx_bytes = gnss_rx_bytes;
    packet.gnss_tx_bytes = gnss_tx_bytes;
    packet.gnss_baudrate = gnss_baudrate;
    packet.gnss_state = gnss_state;
    packet.gcs_port = gcs_port;
    packet.gnss_port = gnss_port;
    packet.serial_count = serial_count;

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), &packet, MAVLINK_MSG_ID_BRINGUP_STATUS_LEN);
#endif

    msg->msgid = MAVLINK_MSG_ID_BRINGUP_STATUS;
#if MAVLINK_CRC_EXTRA
    return mavlink_finalize_message_buffer(msg, system_id, component_id, _status, MAVLINK_MSG_ID_BRINGUP_STATUS_MIN_LEN, MAVLINK_MSG_ID_BRINGUP_STATUS_LEN, MAVLINK_MSG_ID_BRINGUP_STATUS_CRC);
#else
    return mavlink_finalize_message_buffer(msg, system_id, component_id, _status, MAVLINK_MSG_ID_BRINGUP_STATUS_MIN_LEN, MAVLINK_MSG_ID_BRINGUP_STATUS_LEN);
#endif
}

/**
 * @brief Pack a bringup_status message on a channel
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param chan The MAVLink channel this message will be sent over
 * @param msg The MAVLink message to compress the data into
 * @param time_boot_ms [ms] Time since boot.
 * @param gnss_rx_bytes  Bytes received from the GNSS port.
 * @param gnss_tx_bytes  Bytes sent to the GNSS port.
 * @param gnss_baudrate [bps] Current GNSS port baudrate.
 * @param gnss_state  GNSS receiver state.
 * @param gcs_port  Serial index used by this link (255: none).
 * @param gnss_port  Serial index reserved for the GNSS receiver (255: none).
 * @param serial_count  Number of serial ports.
 * @return length of the message in bytes (excluding serial stream start sign)
 */
static inline uint16_t mavlink_msg_bringup_status_pack_chan(uint8_t system_id, uint8_t component_id, uint8_t chan,
                               mavlink_message_t* msg,
                                   uint32_t time_boot_ms,uint32_t gnss_rx_bytes,uint32_t gnss_tx_bytes,uint32_t gnss_baudrate,uint8_t gnss_state,uint8_t gcs_port,uint8_t gnss_port,uint8_t serial_count)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_BRINGUP_STATUS_LEN];
    _mav_put_uint32_t(buf, 0, time_boot_ms);
    _mav_put_uint32_t(buf, 4, gnss_rx_bytes);
    _mav_put_uint32_t(buf, 8, gnss_tx_bytes);
    _mav_put_uint32_t(buf, 12, gnss_baudrate);
    _mav_put_uint8_t(buf, 16, gnss_state);
    _mav_put_uint8_t(buf, 17, gcs_port);
    _mav_put_uint8_t(buf, 18, gnss_port);
    _mav_put_uint8_t(buf, 19, serial_count);

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), buf, MAVLINK_MSG_ID_BRINGUP_STATUS_LEN);
#else
    mavlink_bringup_status_t packet;
    packet.time_boot_ms = time_boot_ms;
    packet.gnss_rx_bytes = gnss_rx_bytes;
    packet.gnss_tx_bytes = gnss_tx_bytes;
    packet.gnss_baudrate = gnss_baudrate;
    packet.gnss_state = gnss_state;
    packet.gcs_port = gcs_port;
    packet.gnss_port = gnss_port;
    packet.serial_count = serial_count;

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), &packet, MAVLINK_MSG_ID_BRINGUP_STATUS_LEN);
#endif

    msg->msgid = MAVLINK_MSG_ID_BRINGUP_STATUS;
    return mavlink_finalize_message_chan(msg, system_id, component_id, chan, MAVLINK_MSG_ID_BRINGUP_STATUS_MIN_LEN, MAVLINK_MSG_ID_BRINGUP_STATUS_LEN, MAVLINK_MSG_ID_BRINGUP_STATUS_CRC);
}

/**
 * @brief Encode a bringup_status struct
 *
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param msg The MAVLink message to compress the data into
 * @param bringup_status C-struct to read the message contents from
 */
static inline uint16_t mavlink_msg_bringup_status_encode(uint8_t system_id, uint8_t component_id, mavlink_message_t* msg, const mavlink_bringup_status_t* bringup_status)
{
    return mavlink_msg_bringup_status_pack(system_id, component_id, msg, bringup_status->time_boot_ms, bringup_status->gnss_rx_bytes, bringup_status->gnss_tx_bytes, bringup_status->gnss_baudrate, bringup_status->gnss_state, bringup_status->gcs_port, bringup_status->gnss_port, bringup_status->serial_count);
}

/**
 * @brief Encode a bringup_status struct on a channel
 *
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param chan The MAVLink channel this message will be sent over
 * @param msg The MAVLink message to compress the data into
 * @param bringup_status C-struct to read the message contents from
 */
static inline uint16_t mavlink_msg_bringup_status_encode_chan(uint8_t system_id, uint8_t component_id, uint8_t chan, mavlink_message_t* msg, const mavlink_bringup_status_t* bringup_status)
{
    return mavlink_msg_bringup_status_pack_chan(system_id, component_id, chan, msg, bringup_status->time_boot_ms, bringup_status->gnss_rx_bytes, bringup_status->gnss_tx_bytes, bringup_status->gnss_baudrate, bringup_status->gnss_state, bringup_status->gcs_port, bringup_status->gnss_port, bringup_status->serial_count);
}

/**
 * @brief Encode a bringup_status struct with provided status structure
 *
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param status MAVLink status structure
 * @param msg The MAVLink message to compress the data into
 * @param bringup_status C-struct to read the message contents from
 */
static inline uint16_t mavlink_msg_bringup_status_encode_status(uint8_t system_id, uint8_t component_id, mavlink_status_t* _status, mavlink_message_t* msg, const mavlink_bringup_status_t* bringup_status)
{
    return mavlink_msg_bringup_status_pack_status(system_id, component_id, _status, msg,  bringup_status->time_boot_ms, bringup_status->gnss_rx_bytes, bringup_status->gnss_tx_bytes, bringup_status->gnss_baudrate, bringup_status->gnss_state, bringup_status->gcs_port, bringup_status->gnss_port, bringup_status->serial_count);
}

/**
 * @brief Send a bringup_status message
 * @param chan MAVLink channel to send the message
 *
 * @param time_boot_ms [ms] Time since boot.
 * @param gnss_rx_bytes  Bytes received from the GNSS port.
 * @param gnss_tx_bytes  Bytes sent to the GNSS port.
 * @param gnss_baudrate [bps] Current GNSS port baudrate.
 * @param gnss_state  GNSS receiver state.
 * @param gcs_port  Serial index used by this link (255: none).
 * @param gnss_port  Serial index reserved for the GNSS receiver (255: none).
 * @param serial_count  Number of serial ports.
 */
#ifdef MAVLINK_USE_CONVENIENCE_FUNCTIONS

static inline void mavlink_msg_bringup_status_send(mavlink_channel_t chan, uint32_t time_boot_ms, uint32_t gnss_rx_bytes, uint32_t gnss_tx_bytes, uint32_t gnss_baudrate, uint8_t gnss_state, uint8_t gcs_port, uint8_t gnss_port, uint8_t serial_count)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_BRINGUP_STATUS_LEN];
    _mav_put_uint32_t(buf, 0, time_boot_ms);
    _mav_put_uint32_t(buf, 4, gnss_rx_bytes);
    _mav_put_uint32_t(buf, 8, gnss_tx_bytes);
    _mav_put_uint32_t(buf, 12, gnss_baudrate);
    _mav_put_uint8_t(buf, 16, gnss_state);
    _mav_put_uint8_t(buf, 17, gcs_port);
    _mav_put_uint8_t(buf, 18, gnss_port);
    _mav_put_uint8_t(buf, 19, serial_count);

    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_BRINGUP_STATUS, buf, MAVLINK_MSG_ID_BRINGUP_STATUS_MIN_LEN, MAVLINK_MSG_ID_BRINGUP_STATUS_LEN, MAVLINK_MSG_ID_BRINGUP_STATUS_CRC);
#else
    mavlink_bringup_status_t packet;
    packet.time_boot_ms = time_boot_ms;
    packet.gnss_rx_bytes = gnss_rx_bytes;
    packet.gnss_tx_bytes = gnss_tx_bytes;
    packet.gnss_baudrate = gnss_baudrate;
    packet.gnss_state = gnss_state;
    packet.gcs_port = gcs_port;
    packet.gnss_port = gnss_port;
    packet.serial_count = serial_count;

    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_BRINGUP_STATUS, (const char *)&packet, MAVLINK_MSG_ID_BRINGUP_STATUS_MIN_LEN, MAVLINK_MSG_ID_BRINGUP_STATUS_LEN, MAVLINK_MSG_ID_BRINGUP_STATUS_CRC);
#endif
}

/**
 * @brief Send a bringup_status message
 * @param chan MAVLink channel to send the message
 * @param struct The MAVLink struct to serialize
 */
static inline void mavlink_msg_bringup_status_send_struct(mavlink_channel_t chan, const mavlink_bringup_status_t* bringup_status)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    mavlink_msg_bringup_status_send(chan, bringup_status->time_boot_ms, bringup_status->gnss_rx_bytes, bringup_status->gnss_tx_bytes, bringup_status->gnss_baudrate, bringup_status->gnss_state, bringup_status->gcs_port, bringup_status->gnss_port, bringup_status->serial_count);
#else
    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_BRINGUP_STATUS, (const char *)bringup_status, MAVLINK_MSG_ID_BRINGUP_STATUS_MIN_LEN, MAVLINK_MSG_ID_BRINGUP_STATUS_LEN, MAVLINK_MSG_ID_BRINGUP_STATUS_CRC);
#endif
}

#if MAVLINK_MSG_ID_BRINGUP_STATUS_LEN <= MAVLINK_MAX_PAYLOAD_LEN
/*
  This variant of _send() can be used to save stack space by reusing
  memory from the receive buffer.  The caller provides a
  mavlink_message_t which is the size of a full mavlink message. This
  is usually the receive buffer for the channel, and allows a reply to an
  incoming message with minimum stack space usage.
 */
static inline void mavlink_msg_bringup_status_send_buf(mavlink_message_t *msgbuf, mavlink_channel_t chan,  uint32_t time_boot_ms, uint32_t gnss_rx_bytes, uint32_t gnss_tx_bytes, uint32_t gnss_baudrate, uint8_t gnss_state, uint8_t gcs_port, uint8_t gnss_port, uint8_t serial_count)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char *buf = (char *)msgbuf;
    _mav_put_uint32_t(buf, 0, time_boot_ms);
    _mav_put_uint32_t(buf, 4, gnss_rx_bytes);
    _mav_put_uint32_t(buf, 8, gnss_tx_bytes);
    _mav_put_uint32_t(buf, 12, gnss_baudrate);
    _mav_put_uint8_t(buf, 16, gnss_state);
    _mav_put_uint8_t(buf, 17, gcs_port);
    _mav_put_uint8_t(buf, 18, gnss_port);
    _mav_put_uint8_t(buf, 19, serial_count);

    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_BRINGUP_STATUS, buf, MAVLINK_MSG_ID_BRINGUP_STATUS_MIN_LEN, MAVLINK_MSG_ID_BRINGUP_STATUS_LEN, MAVLINK_MSG_ID_BRINGUP_STATUS_CRC);
#else
    mavlink_bringup_status_t *packet = (mavlink_bringup_status_t *)msgbuf;
    packet->time_boot_ms = time_boot_ms;
    packet->gnss_rx_bytes = gnss_rx_bytes;
    packet->gnss_tx_bytes = gnss_tx_bytes;
    packet->gnss_baudrate = gnss_baudrate;
    packet->gnss_state = gnss_state;
    packet->gcs_port = gcs_port;
    packet->gnss_port = gnss_port;
    packet->serial_count = serial_count;

    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_BRINGUP_STATUS, (const char *)packet, MAVLINK_MSG_ID_BRINGUP_STATUS_MIN_LEN, MAVLINK_MSG_ID_BRINGUP_STATUS_LEN, MAVLINK_MSG_ID_BRINGUP_STATUS_CRC);
#endif
}
#endif

#endif

// MESSAGE BRINGUP_STATUS UNPACKING


/**
 * @brief Get field time_boot_ms from bringup_status message
 *
 * @return [ms] Time since boot.
 */
static inline uint32_t mavlink_msg_bringup_status_get_time_boot_ms(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint32_t(msg,  0);
}

/**
 * @brief Get field gnss_rx_bytes from bringup_status message
 *
 * @return  Bytes received from the GNSS port.
 */
static inline uint32_t mavlink_msg_bringup_status_get_gnss_rx_bytes(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint32_t(msg,  4);
}

/**
 * @brief Get field gnss_tx_bytes from bringup_status message
 *
 * @return  Bytes sent to the GNSS port.
 */
static inline uint32_t mavlink_msg_bringup_status_get_gnss_tx_bytes(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint32_t(msg,  8);
}

/**
 * @brief Get field gnss_baudrate from bringup_status message
 *
 * @return [bps] Current GNSS port baudrate.
 */
static inline uint32_t mavlink_msg_bringup_status_get_gnss_baudrate(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint32_t(msg,  12);
}

/**
 * @brief Get field gnss_state from bringup_status message
 *
 * @return  GNSS receiver state.
 */
static inline uint8_t mavlink_msg_bringup_status_get_gnss_state(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  16);
}

/**
 * @brief Get field gcs_port from bringup_status message
 *
 * @return  Serial index used by this link (255: none).
 */
static inline uint8_t mavlink_msg_bringup_status_get_gcs_port(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  17);
}

/**
 * @brief Get field gnss_port from bringup_status message
 *
 * @return  Serial index reserved for the GNSS receiver (255: none).
 */
static inline uint8_t mavlink_msg_bringup_status_get_gnss_port(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  18);
}

/**
 * @brief Get field serial_count from bringup_status message
 *
 * @return  Number of serial ports.
 */
static inline uint8_t mavlink_msg_bringup_status_get_serial_count(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  19);
}

/**
 * @brief Decode a bringup_status message into a struct
 *
 * @param msg The message to decode
 * @param bringup_status C-struct to decode the message contents into
 */
static inline void mavlink_msg_bringup_status_decode(const mavlink_message_t* msg, mavlink_bringup_status_t* bringup_status)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    bringup_status->time_boot_ms = mavlink_msg_bringup_status_get_time_boot_ms(msg);
    bringup_status->gnss_rx_bytes = mavlink_msg_bringup_status_get_gnss_rx_bytes(msg);
    bringup_status->gnss_tx_bytes = mavlink_msg_bringup_status_get_gnss_tx_bytes(msg);
    bringup_status->gnss_baudrate = mavlink_msg_bringup_status_get_gnss_baudrate(msg);
    bringup_status->gnss_state = mavlink_msg_bringup_status_get_gnss_state(msg);
    bringup_status->gcs_port = mavlink_msg_bringup_status_get_gcs_port(msg);
    bringup_status->gnss_port = mavlink_msg_bringup_status_get_gnss_port(msg);
    bringup_status->serial_count = mavlink_msg_bringup_status_get_serial_count(msg);
#else
        uint8_t len = msg->len < MAVLINK_MSG_ID_BRINGUP_STATUS_LEN? msg->len : MAVLINK_MSG_ID_BRINGUP_STATUS_LEN;
        memset(bringup_status, 0, MAVLINK_MSG_ID_BRINGUP_STATUS_LEN);
    memcpy(bringup_status, _MAV_PAYLOAD(msg), len);
#endif
}
