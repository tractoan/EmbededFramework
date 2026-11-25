#pragma once
// MESSAGE IMU_DATA PACKING

#include <stdint.h>

#define MAVLINK_MSG_ID_IMU_DATA 184


typedef struct __mavlink_imu_data_t {
 uint32_t time_boot_ms; /*< [ms] Time since boot.*/
 uint32_t frame_count; /*<  Valid frames received.*/
 uint32_t error_count; /*<  Frames rejected (FCS, length, checksum).*/
 float gyro[3]; /*< [rad/s] Angular rate X, Y, Z.*/
 float accel[3]; /*< [m/s/s] Specific force X, Y, Z.*/
 float temperature; /*< [degC] Temperature (NaN: not available).*/
 uint16_t status; /*<  Raw IMU status word.*/
 uint16_t rate_hz; /*< [Hz] Measured valid frame rate.*/
 uint8_t imu_id; /*<  IMU index.*/
 uint8_t imu_type; /*<  IMU format id (1: ln200, 2: hg1700).*/
 uint8_t flags; /*<  Status flags.*/
 uint8_t raw_len; /*<  Valid bytes in raw.*/
 uint8_t raw[48]; /*<  Start of the last raw frame (for ICD cross-check).*/
} mavlink_imu_data_t;

#define MAVLINK_MSG_ID_IMU_DATA_LEN 96
#define MAVLINK_MSG_ID_IMU_DATA_MIN_LEN 96
#define MAVLINK_MSG_ID_184_LEN 96
#define MAVLINK_MSG_ID_184_MIN_LEN 96

#define MAVLINK_MSG_ID_IMU_DATA_CRC 79
#define MAVLINK_MSG_ID_184_CRC 79

#define MAVLINK_MSG_IMU_DATA_FIELD_GYRO_LEN 3
#define MAVLINK_MSG_IMU_DATA_FIELD_ACCEL_LEN 3
#define MAVLINK_MSG_IMU_DATA_FIELD_RAW_LEN 48

#if MAVLINK_COMMAND_24BIT
#define MAVLINK_MESSAGE_INFO_IMU_DATA { \
    184, \
    "IMU_DATA", \
    13, \
    {  { "time_boot_ms", NULL, MAVLINK_TYPE_UINT32_T, 0, 0, offsetof(mavlink_imu_data_t, time_boot_ms) }, \
         { "frame_count", NULL, MAVLINK_TYPE_UINT32_T, 0, 4, offsetof(mavlink_imu_data_t, frame_count) }, \
         { "error_count", NULL, MAVLINK_TYPE_UINT32_T, 0, 8, offsetof(mavlink_imu_data_t, error_count) }, \
         { "gyro", NULL, MAVLINK_TYPE_FLOAT, 3, 12, offsetof(mavlink_imu_data_t, gyro) }, \
         { "accel", NULL, MAVLINK_TYPE_FLOAT, 3, 24, offsetof(mavlink_imu_data_t, accel) }, \
         { "temperature", NULL, MAVLINK_TYPE_FLOAT, 0, 36, offsetof(mavlink_imu_data_t, temperature) }, \
         { "status", NULL, MAVLINK_TYPE_UINT16_T, 0, 40, offsetof(mavlink_imu_data_t, status) }, \
         { "rate_hz", NULL, MAVLINK_TYPE_UINT16_T, 0, 42, offsetof(mavlink_imu_data_t, rate_hz) }, \
         { "imu_id", NULL, MAVLINK_TYPE_UINT8_T, 0, 44, offsetof(mavlink_imu_data_t, imu_id) }, \
         { "imu_type", NULL, MAVLINK_TYPE_UINT8_T, 0, 45, offsetof(mavlink_imu_data_t, imu_type) }, \
         { "flags", NULL, MAVLINK_TYPE_UINT8_T, 0, 46, offsetof(mavlink_imu_data_t, flags) }, \
         { "raw_len", NULL, MAVLINK_TYPE_UINT8_T, 0, 47, offsetof(mavlink_imu_data_t, raw_len) }, \
         { "raw", NULL, MAVLINK_TYPE_UINT8_T, 48, 48, offsetof(mavlink_imu_data_t, raw) }, \
         } \
}
#else
#define MAVLINK_MESSAGE_INFO_IMU_DATA { \
    "IMU_DATA", \
    13, \
    {  { "time_boot_ms", NULL, MAVLINK_TYPE_UINT32_T, 0, 0, offsetof(mavlink_imu_data_t, time_boot_ms) }, \
         { "frame_count", NULL, MAVLINK_TYPE_UINT32_T, 0, 4, offsetof(mavlink_imu_data_t, frame_count) }, \
         { "error_count", NULL, MAVLINK_TYPE_UINT32_T, 0, 8, offsetof(mavlink_imu_data_t, error_count) }, \
         { "gyro", NULL, MAVLINK_TYPE_FLOAT, 3, 12, offsetof(mavlink_imu_data_t, gyro) }, \
         { "accel", NULL, MAVLINK_TYPE_FLOAT, 3, 24, offsetof(mavlink_imu_data_t, accel) }, \
         { "temperature", NULL, MAVLINK_TYPE_FLOAT, 0, 36, offsetof(mavlink_imu_data_t, temperature) }, \
         { "status", NULL, MAVLINK_TYPE_UINT16_T, 0, 40, offsetof(mavlink_imu_data_t, status) }, \
         { "rate_hz", NULL, MAVLINK_TYPE_UINT16_T, 0, 42, offsetof(mavlink_imu_data_t, rate_hz) }, \
         { "imu_id", NULL, MAVLINK_TYPE_UINT8_T, 0, 44, offsetof(mavlink_imu_data_t, imu_id) }, \
         { "imu_type", NULL, MAVLINK_TYPE_UINT8_T, 0, 45, offsetof(mavlink_imu_data_t, imu_type) }, \
         { "flags", NULL, MAVLINK_TYPE_UINT8_T, 0, 46, offsetof(mavlink_imu_data_t, flags) }, \
         { "raw_len", NULL, MAVLINK_TYPE_UINT8_T, 0, 47, offsetof(mavlink_imu_data_t, raw_len) }, \
         { "raw", NULL, MAVLINK_TYPE_UINT8_T, 48, 48, offsetof(mavlink_imu_data_t, raw) }, \
         } \
}
#endif

/**
 * @brief Pack a imu_data message
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param msg The MAVLink message to compress the data into
 *
 * @param time_boot_ms [ms] Time since boot.
 * @param frame_count  Valid frames received.
 * @param error_count  Frames rejected (FCS, length, checksum).
 * @param gyro [rad/s] Angular rate X, Y, Z.
 * @param accel [m/s/s] Specific force X, Y, Z.
 * @param temperature [degC] Temperature (NaN: not available).
 * @param status  Raw IMU status word.
 * @param rate_hz [Hz] Measured valid frame rate.
 * @param imu_id  IMU index.
 * @param imu_type  IMU format id (1: ln200, 2: hg1700).
 * @param flags  Status flags.
 * @param raw_len  Valid bytes in raw.
 * @param raw  Start of the last raw frame (for ICD cross-check).
 * @return length of the message in bytes (excluding serial stream start sign)
 */
static inline uint16_t mavlink_msg_imu_data_pack(uint8_t system_id, uint8_t component_id, mavlink_message_t* msg,
                               uint32_t time_boot_ms, uint32_t frame_count, uint32_t error_count, const float *gyro, const float *accel, float temperature, uint16_t status, uint16_t rate_hz, uint8_t imu_id, uint8_t imu_type, uint8_t flags, uint8_t raw_len, const uint8_t *raw)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_IMU_DATA_LEN];
    _mav_put_uint32_t(buf, 0, time_boot_ms);
    _mav_put_uint32_t(buf, 4, frame_count);
    _mav_put_uint32_t(buf, 8, error_count);
    _mav_put_float(buf, 36, temperature);
    _mav_put_uint16_t(buf, 40, status);
    _mav_put_uint16_t(buf, 42, rate_hz);
    _mav_put_uint8_t(buf, 44, imu_id);
    _mav_put_uint8_t(buf, 45, imu_type);
    _mav_put_uint8_t(buf, 46, flags);
    _mav_put_uint8_t(buf, 47, raw_len);
    _mav_put_float_array(buf, 12, gyro, 3);
    _mav_put_float_array(buf, 24, accel, 3);
    _mav_put_uint8_t_array(buf, 48, raw, 48);
        memcpy(_MAV_PAYLOAD_NON_CONST(msg), buf, MAVLINK_MSG_ID_IMU_DATA_LEN);
#else
    mavlink_imu_data_t packet;
    packet.time_boot_ms = time_boot_ms;
    packet.frame_count = frame_count;
    packet.error_count = error_count;
    packet.temperature = temperature;
    packet.status = status;
    packet.rate_hz = rate_hz;
    packet.imu_id = imu_id;
    packet.imu_type = imu_type;
    packet.flags = flags;
    packet.raw_len = raw_len;
    mav_array_memcpy(packet.gyro, gyro, sizeof(float)*3);
    mav_array_memcpy(packet.accel, accel, sizeof(float)*3);
    mav_array_memcpy(packet.raw, raw, sizeof(uint8_t)*48);
        memcpy(_MAV_PAYLOAD_NON_CONST(msg), &packet, MAVLINK_MSG_ID_IMU_DATA_LEN);
#endif

    msg->msgid = MAVLINK_MSG_ID_IMU_DATA;
    return mavlink_finalize_message(msg, system_id, component_id, MAVLINK_MSG_ID_IMU_DATA_MIN_LEN, MAVLINK_MSG_ID_IMU_DATA_LEN, MAVLINK_MSG_ID_IMU_DATA_CRC);
}

/**
 * @brief Pack a imu_data message
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param status MAVLink status structure
 * @param msg The MAVLink message to compress the data into
 *
 * @param time_boot_ms [ms] Time since boot.
 * @param frame_count  Valid frames received.
 * @param error_count  Frames rejected (FCS, length, checksum).
 * @param gyro [rad/s] Angular rate X, Y, Z.
 * @param accel [m/s/s] Specific force X, Y, Z.
 * @param temperature [degC] Temperature (NaN: not available).
 * @param status  Raw IMU status word.
 * @param rate_hz [Hz] Measured valid frame rate.
 * @param imu_id  IMU index.
 * @param imu_type  IMU format id (1: ln200, 2: hg1700).
 * @param flags  Status flags.
 * @param raw_len  Valid bytes in raw.
 * @param raw  Start of the last raw frame (for ICD cross-check).
 * @return length of the message in bytes (excluding serial stream start sign)
 */
static inline uint16_t mavlink_msg_imu_data_pack_status(uint8_t system_id, uint8_t component_id, mavlink_status_t *_status, mavlink_message_t* msg,
                               uint32_t time_boot_ms, uint32_t frame_count, uint32_t error_count, const float *gyro, const float *accel, float temperature, uint16_t status, uint16_t rate_hz, uint8_t imu_id, uint8_t imu_type, uint8_t flags, uint8_t raw_len, const uint8_t *raw)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_IMU_DATA_LEN];
    _mav_put_uint32_t(buf, 0, time_boot_ms);
    _mav_put_uint32_t(buf, 4, frame_count);
    _mav_put_uint32_t(buf, 8, error_count);
    _mav_put_float(buf, 36, temperature);
    _mav_put_uint16_t(buf, 40, status);
    _mav_put_uint16_t(buf, 42, rate_hz);
    _mav_put_uint8_t(buf, 44, imu_id);
    _mav_put_uint8_t(buf, 45, imu_type);
    _mav_put_uint8_t(buf, 46, flags);
    _mav_put_uint8_t(buf, 47, raw_len);
    _mav_put_float_array(buf, 12, gyro, 3);
    _mav_put_float_array(buf, 24, accel, 3);
    _mav_put_uint8_t_array(buf, 48, raw, 48);
        memcpy(_MAV_PAYLOAD_NON_CONST(msg), buf, MAVLINK_MSG_ID_IMU_DATA_LEN);
#else
    mavlink_imu_data_t packet;
    packet.time_boot_ms = time_boot_ms;
    packet.frame_count = frame_count;
    packet.error_count = error_count;
    packet.temperature = temperature;
    packet.status = status;
    packet.rate_hz = rate_hz;
    packet.imu_id = imu_id;
    packet.imu_type = imu_type;
    packet.flags = flags;
    packet.raw_len = raw_len;
    mav_array_memcpy(packet.gyro, gyro, sizeof(float)*3);
    mav_array_memcpy(packet.accel, accel, sizeof(float)*3);
    mav_array_memcpy(packet.raw, raw, sizeof(uint8_t)*48);
        memcpy(_MAV_PAYLOAD_NON_CONST(msg), &packet, MAVLINK_MSG_ID_IMU_DATA_LEN);
#endif

    msg->msgid = MAVLINK_MSG_ID_IMU_DATA;
#if MAVLINK_CRC_EXTRA
    return mavlink_finalize_message_buffer(msg, system_id, component_id, _status, MAVLINK_MSG_ID_IMU_DATA_MIN_LEN, MAVLINK_MSG_ID_IMU_DATA_LEN, MAVLINK_MSG_ID_IMU_DATA_CRC);
#else
    return mavlink_finalize_message_buffer(msg, system_id, component_id, _status, MAVLINK_MSG_ID_IMU_DATA_MIN_LEN, MAVLINK_MSG_ID_IMU_DATA_LEN);
#endif
}

/**
 * @brief Pack a imu_data message on a channel
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param chan The MAVLink channel this message will be sent over
 * @param msg The MAVLink message to compress the data into
 * @param time_boot_ms [ms] Time since boot.
 * @param frame_count  Valid frames received.
 * @param error_count  Frames rejected (FCS, length, checksum).
 * @param gyro [rad/s] Angular rate X, Y, Z.
 * @param accel [m/s/s] Specific force X, Y, Z.
 * @param temperature [degC] Temperature (NaN: not available).
 * @param status  Raw IMU status word.
 * @param rate_hz [Hz] Measured valid frame rate.
 * @param imu_id  IMU index.
 * @param imu_type  IMU format id (1: ln200, 2: hg1700).
 * @param flags  Status flags.
 * @param raw_len  Valid bytes in raw.
 * @param raw  Start of the last raw frame (for ICD cross-check).
 * @return length of the message in bytes (excluding serial stream start sign)
 */
static inline uint16_t mavlink_msg_imu_data_pack_chan(uint8_t system_id, uint8_t component_id, uint8_t chan,
                               mavlink_message_t* msg,
                                   uint32_t time_boot_ms,uint32_t frame_count,uint32_t error_count,const float *gyro,const float *accel,float temperature,uint16_t status,uint16_t rate_hz,uint8_t imu_id,uint8_t imu_type,uint8_t flags,uint8_t raw_len,const uint8_t *raw)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_IMU_DATA_LEN];
    _mav_put_uint32_t(buf, 0, time_boot_ms);
    _mav_put_uint32_t(buf, 4, frame_count);
    _mav_put_uint32_t(buf, 8, error_count);
    _mav_put_float(buf, 36, temperature);
    _mav_put_uint16_t(buf, 40, status);
    _mav_put_uint16_t(buf, 42, rate_hz);
    _mav_put_uint8_t(buf, 44, imu_id);
    _mav_put_uint8_t(buf, 45, imu_type);
    _mav_put_uint8_t(buf, 46, flags);
    _mav_put_uint8_t(buf, 47, raw_len);
    _mav_put_float_array(buf, 12, gyro, 3);
    _mav_put_float_array(buf, 24, accel, 3);
    _mav_put_uint8_t_array(buf, 48, raw, 48);
        memcpy(_MAV_PAYLOAD_NON_CONST(msg), buf, MAVLINK_MSG_ID_IMU_DATA_LEN);
#else
    mavlink_imu_data_t packet;
    packet.time_boot_ms = time_boot_ms;
    packet.frame_count = frame_count;
    packet.error_count = error_count;
    packet.temperature = temperature;
    packet.status = status;
    packet.rate_hz = rate_hz;
    packet.imu_id = imu_id;
    packet.imu_type = imu_type;
    packet.flags = flags;
    packet.raw_len = raw_len;
    mav_array_memcpy(packet.gyro, gyro, sizeof(float)*3);
    mav_array_memcpy(packet.accel, accel, sizeof(float)*3);
    mav_array_memcpy(packet.raw, raw, sizeof(uint8_t)*48);
        memcpy(_MAV_PAYLOAD_NON_CONST(msg), &packet, MAVLINK_MSG_ID_IMU_DATA_LEN);
#endif

    msg->msgid = MAVLINK_MSG_ID_IMU_DATA;
    return mavlink_finalize_message_chan(msg, system_id, component_id, chan, MAVLINK_MSG_ID_IMU_DATA_MIN_LEN, MAVLINK_MSG_ID_IMU_DATA_LEN, MAVLINK_MSG_ID_IMU_DATA_CRC);
}

/**
 * @brief Encode a imu_data struct
 *
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param msg The MAVLink message to compress the data into
 * @param imu_data C-struct to read the message contents from
 */
static inline uint16_t mavlink_msg_imu_data_encode(uint8_t system_id, uint8_t component_id, mavlink_message_t* msg, const mavlink_imu_data_t* imu_data)
{
    return mavlink_msg_imu_data_pack(system_id, component_id, msg, imu_data->time_boot_ms, imu_data->frame_count, imu_data->error_count, imu_data->gyro, imu_data->accel, imu_data->temperature, imu_data->status, imu_data->rate_hz, imu_data->imu_id, imu_data->imu_type, imu_data->flags, imu_data->raw_len, imu_data->raw);
}

/**
 * @brief Encode a imu_data struct on a channel
 *
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param chan The MAVLink channel this message will be sent over
 * @param msg The MAVLink message to compress the data into
 * @param imu_data C-struct to read the message contents from
 */
static inline uint16_t mavlink_msg_imu_data_encode_chan(uint8_t system_id, uint8_t component_id, uint8_t chan, mavlink_message_t* msg, const mavlink_imu_data_t* imu_data)
{
    return mavlink_msg_imu_data_pack_chan(system_id, component_id, chan, msg, imu_data->time_boot_ms, imu_data->frame_count, imu_data->error_count, imu_data->gyro, imu_data->accel, imu_data->temperature, imu_data->status, imu_data->rate_hz, imu_data->imu_id, imu_data->imu_type, imu_data->flags, imu_data->raw_len, imu_data->raw);
}

/**
 * @brief Encode a imu_data struct with provided status structure
 *
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param status MAVLink status structure
 * @param msg The MAVLink message to compress the data into
 * @param imu_data C-struct to read the message contents from
 */
static inline uint16_t mavlink_msg_imu_data_encode_status(uint8_t system_id, uint8_t component_id, mavlink_status_t* _status, mavlink_message_t* msg, const mavlink_imu_data_t* imu_data)
{
    return mavlink_msg_imu_data_pack_status(system_id, component_id, _status, msg,  imu_data->time_boot_ms, imu_data->frame_count, imu_data->error_count, imu_data->gyro, imu_data->accel, imu_data->temperature, imu_data->status, imu_data->rate_hz, imu_data->imu_id, imu_data->imu_type, imu_data->flags, imu_data->raw_len, imu_data->raw);
}

/**
 * @brief Send a imu_data message
 * @param chan MAVLink channel to send the message
 *
 * @param time_boot_ms [ms] Time since boot.
 * @param frame_count  Valid frames received.
 * @param error_count  Frames rejected (FCS, length, checksum).
 * @param gyro [rad/s] Angular rate X, Y, Z.
 * @param accel [m/s/s] Specific force X, Y, Z.
 * @param temperature [degC] Temperature (NaN: not available).
 * @param status  Raw IMU status word.
 * @param rate_hz [Hz] Measured valid frame rate.
 * @param imu_id  IMU index.
 * @param imu_type  IMU format id (1: ln200, 2: hg1700).
 * @param flags  Status flags.
 * @param raw_len  Valid bytes in raw.
 * @param raw  Start of the last raw frame (for ICD cross-check).
 */
#ifdef MAVLINK_USE_CONVENIENCE_FUNCTIONS

static inline void mavlink_msg_imu_data_send(mavlink_channel_t chan, uint32_t time_boot_ms, uint32_t frame_count, uint32_t error_count, const float *gyro, const float *accel, float temperature, uint16_t status, uint16_t rate_hz, uint8_t imu_id, uint8_t imu_type, uint8_t flags, uint8_t raw_len, const uint8_t *raw)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_IMU_DATA_LEN];
    _mav_put_uint32_t(buf, 0, time_boot_ms);
    _mav_put_uint32_t(buf, 4, frame_count);
    _mav_put_uint32_t(buf, 8, error_count);
    _mav_put_float(buf, 36, temperature);
    _mav_put_uint16_t(buf, 40, status);
    _mav_put_uint16_t(buf, 42, rate_hz);
    _mav_put_uint8_t(buf, 44, imu_id);
    _mav_put_uint8_t(buf, 45, imu_type);
    _mav_put_uint8_t(buf, 46, flags);
    _mav_put_uint8_t(buf, 47, raw_len);
    _mav_put_float_array(buf, 12, gyro, 3);
    _mav_put_float_array(buf, 24, accel, 3);
    _mav_put_uint8_t_array(buf, 48, raw, 48);
    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_IMU_DATA, buf, MAVLINK_MSG_ID_IMU_DATA_MIN_LEN, MAVLINK_MSG_ID_IMU_DATA_LEN, MAVLINK_MSG_ID_IMU_DATA_CRC);
#else
    mavlink_imu_data_t packet;
    packet.time_boot_ms = time_boot_ms;
    packet.frame_count = frame_count;
    packet.error_count = error_count;
    packet.temperature = temperature;
    packet.status = status;
    packet.rate_hz = rate_hz;
    packet.imu_id = imu_id;
    packet.imu_type = imu_type;
    packet.flags = flags;
    packet.raw_len = raw_len;
    mav_array_memcpy(packet.gyro, gyro, sizeof(float)*3);
    mav_array_memcpy(packet.accel, accel, sizeof(float)*3);
    mav_array_memcpy(packet.raw, raw, sizeof(uint8_t)*48);
    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_IMU_DATA, (const char *)&packet, MAVLINK_MSG_ID_IMU_DATA_MIN_LEN, MAVLINK_MSG_ID_IMU_DATA_LEN, MAVLINK_MSG_ID_IMU_DATA_CRC);
#endif
}

/**
 * @brief Send a imu_data message
 * @param chan MAVLink channel to send the message
 * @param struct The MAVLink struct to serialize
 */
static inline void mavlink_msg_imu_data_send_struct(mavlink_channel_t chan, const mavlink_imu_data_t* imu_data)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    mavlink_msg_imu_data_send(chan, imu_data->time_boot_ms, imu_data->frame_count, imu_data->error_count, imu_data->gyro, imu_data->accel, imu_data->temperature, imu_data->status, imu_data->rate_hz, imu_data->imu_id, imu_data->imu_type, imu_data->flags, imu_data->raw_len, imu_data->raw);
#else
    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_IMU_DATA, (const char *)imu_data, MAVLINK_MSG_ID_IMU_DATA_MIN_LEN, MAVLINK_MSG_ID_IMU_DATA_LEN, MAVLINK_MSG_ID_IMU_DATA_CRC);
#endif
}

#if MAVLINK_MSG_ID_IMU_DATA_LEN <= MAVLINK_MAX_PAYLOAD_LEN
/*
  This variant of _send() can be used to save stack space by reusing
  memory from the receive buffer.  The caller provides a
  mavlink_message_t which is the size of a full mavlink message. This
  is usually the receive buffer for the channel, and allows a reply to an
  incoming message with minimum stack space usage.
 */
static inline void mavlink_msg_imu_data_send_buf(mavlink_message_t *msgbuf, mavlink_channel_t chan,  uint32_t time_boot_ms, uint32_t frame_count, uint32_t error_count, const float *gyro, const float *accel, float temperature, uint16_t status, uint16_t rate_hz, uint8_t imu_id, uint8_t imu_type, uint8_t flags, uint8_t raw_len, const uint8_t *raw)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char *buf = (char *)msgbuf;
    _mav_put_uint32_t(buf, 0, time_boot_ms);
    _mav_put_uint32_t(buf, 4, frame_count);
    _mav_put_uint32_t(buf, 8, error_count);
    _mav_put_float(buf, 36, temperature);
    _mav_put_uint16_t(buf, 40, status);
    _mav_put_uint16_t(buf, 42, rate_hz);
    _mav_put_uint8_t(buf, 44, imu_id);
    _mav_put_uint8_t(buf, 45, imu_type);
    _mav_put_uint8_t(buf, 46, flags);
    _mav_put_uint8_t(buf, 47, raw_len);
    _mav_put_float_array(buf, 12, gyro, 3);
    _mav_put_float_array(buf, 24, accel, 3);
    _mav_put_uint8_t_array(buf, 48, raw, 48);
    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_IMU_DATA, buf, MAVLINK_MSG_ID_IMU_DATA_MIN_LEN, MAVLINK_MSG_ID_IMU_DATA_LEN, MAVLINK_MSG_ID_IMU_DATA_CRC);
#else
    mavlink_imu_data_t *packet = (mavlink_imu_data_t *)msgbuf;
    packet->time_boot_ms = time_boot_ms;
    packet->frame_count = frame_count;
    packet->error_count = error_count;
    packet->temperature = temperature;
    packet->status = status;
    packet->rate_hz = rate_hz;
    packet->imu_id = imu_id;
    packet->imu_type = imu_type;
    packet->flags = flags;
    packet->raw_len = raw_len;
    mav_array_memcpy(packet->gyro, gyro, sizeof(float)*3);
    mav_array_memcpy(packet->accel, accel, sizeof(float)*3);
    mav_array_memcpy(packet->raw, raw, sizeof(uint8_t)*48);
    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_IMU_DATA, (const char *)packet, MAVLINK_MSG_ID_IMU_DATA_MIN_LEN, MAVLINK_MSG_ID_IMU_DATA_LEN, MAVLINK_MSG_ID_IMU_DATA_CRC);
#endif
}
#endif

#endif

// MESSAGE IMU_DATA UNPACKING


/**
 * @brief Get field time_boot_ms from imu_data message
 *
 * @return [ms] Time since boot.
 */
static inline uint32_t mavlink_msg_imu_data_get_time_boot_ms(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint32_t(msg,  0);
}

/**
 * @brief Get field frame_count from imu_data message
 *
 * @return  Valid frames received.
 */
static inline uint32_t mavlink_msg_imu_data_get_frame_count(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint32_t(msg,  4);
}

/**
 * @brief Get field error_count from imu_data message
 *
 * @return  Frames rejected (FCS, length, checksum).
 */
static inline uint32_t mavlink_msg_imu_data_get_error_count(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint32_t(msg,  8);
}

/**
 * @brief Get field gyro from imu_data message
 *
 * @return [rad/s] Angular rate X, Y, Z.
 */
static inline uint16_t mavlink_msg_imu_data_get_gyro(const mavlink_message_t* msg, float *gyro)
{
    return _MAV_RETURN_float_array(msg, gyro, 3,  12);
}

/**
 * @brief Get field accel from imu_data message
 *
 * @return [m/s/s] Specific force X, Y, Z.
 */
static inline uint16_t mavlink_msg_imu_data_get_accel(const mavlink_message_t* msg, float *accel)
{
    return _MAV_RETURN_float_array(msg, accel, 3,  24);
}

/**
 * @brief Get field temperature from imu_data message
 *
 * @return [degC] Temperature (NaN: not available).
 */
static inline float mavlink_msg_imu_data_get_temperature(const mavlink_message_t* msg)
{
    return _MAV_RETURN_float(msg,  36);
}

/**
 * @brief Get field status from imu_data message
 *
 * @return  Raw IMU status word.
 */
static inline uint16_t mavlink_msg_imu_data_get_status(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint16_t(msg,  40);
}

/**
 * @brief Get field rate_hz from imu_data message
 *
 * @return [Hz] Measured valid frame rate.
 */
static inline uint16_t mavlink_msg_imu_data_get_rate_hz(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint16_t(msg,  42);
}

/**
 * @brief Get field imu_id from imu_data message
 *
 * @return  IMU index.
 */
static inline uint8_t mavlink_msg_imu_data_get_imu_id(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  44);
}

/**
 * @brief Get field imu_type from imu_data message
 *
 * @return  IMU format id (1: ln200, 2: hg1700).
 */
static inline uint8_t mavlink_msg_imu_data_get_imu_type(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  45);
}

/**
 * @brief Get field flags from imu_data message
 *
 * @return  Status flags.
 */
static inline uint8_t mavlink_msg_imu_data_get_flags(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  46);
}

/**
 * @brief Get field raw_len from imu_data message
 *
 * @return  Valid bytes in raw.
 */
static inline uint8_t mavlink_msg_imu_data_get_raw_len(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  47);
}

/**
 * @brief Get field raw from imu_data message
 *
 * @return  Start of the last raw frame (for ICD cross-check).
 */
static inline uint16_t mavlink_msg_imu_data_get_raw(const mavlink_message_t* msg, uint8_t *raw)
{
    return _MAV_RETURN_uint8_t_array(msg, raw, 48,  48);
}

/**
 * @brief Decode a imu_data message into a struct
 *
 * @param msg The message to decode
 * @param imu_data C-struct to decode the message contents into
 */
static inline void mavlink_msg_imu_data_decode(const mavlink_message_t* msg, mavlink_imu_data_t* imu_data)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    imu_data->time_boot_ms = mavlink_msg_imu_data_get_time_boot_ms(msg);
    imu_data->frame_count = mavlink_msg_imu_data_get_frame_count(msg);
    imu_data->error_count = mavlink_msg_imu_data_get_error_count(msg);
    mavlink_msg_imu_data_get_gyro(msg, imu_data->gyro);
    mavlink_msg_imu_data_get_accel(msg, imu_data->accel);
    imu_data->temperature = mavlink_msg_imu_data_get_temperature(msg);
    imu_data->status = mavlink_msg_imu_data_get_status(msg);
    imu_data->rate_hz = mavlink_msg_imu_data_get_rate_hz(msg);
    imu_data->imu_id = mavlink_msg_imu_data_get_imu_id(msg);
    imu_data->imu_type = mavlink_msg_imu_data_get_imu_type(msg);
    imu_data->flags = mavlink_msg_imu_data_get_flags(msg);
    imu_data->raw_len = mavlink_msg_imu_data_get_raw_len(msg);
    mavlink_msg_imu_data_get_raw(msg, imu_data->raw);
#else
        uint8_t len = msg->len < MAVLINK_MSG_ID_IMU_DATA_LEN? msg->len : MAVLINK_MSG_ID_IMU_DATA_LEN;
        memset(imu_data, 0, MAVLINK_MSG_ID_IMU_DATA_LEN);
    memcpy(imu_data, _MAV_PAYLOAD(msg), len);
#endif
}
