#pragma once
// MESSAGE GNSS_FIX PACKING

#include <stdint.h>

#define MAVLINK_MSG_ID_GNSS_FIX 185


typedef struct __mavlink_gnss_fix_t {
 uint64_t time_unix_usec; /*< [us] UTC time as UNIX epoch (0: date not known yet).*/
 uint32_t time_utc_ms; /*< [ms] UTC time of day (ms since 00:00:00).*/
 int32_t lat; /*< [degE7] Latitude, north positive.*/
 int32_t lon; /*< [degE7] Longitude, east positive.*/
 int32_t alt; /*< [mm] Altitude above mean sea level.*/
 uint16_t year; /*<  UTC year (0: unknown).*/
 uint16_t hdop; /*<  HDOP x 100 (UINT16_MAX: unknown).*/
 uint16_t speed; /*< [cm/s] Ground speed (UINT16_MAX: unknown).*/
 uint16_t course; /*< [cdeg] Course over ground (UINT16_MAX: unknown).*/
 uint8_t month; /*<  UTC month 1..12 (0: unknown).*/
 uint8_t day; /*<  UTC day 1..31 (0: unknown).*/
 uint8_t fix_quality; /*<  GGA fix quality: 0 none, 1 GPS, 2 DGPS, 4 RTK fixed, 5 RTK float, 6 estimated.*/
 uint8_t satellites; /*<  Satellites used in the solution.*/
 uint8_t flags; /*<  Validity flags.*/
} mavlink_gnss_fix_t;

#define MAVLINK_MSG_ID_GNSS_FIX_LEN 37
#define MAVLINK_MSG_ID_GNSS_FIX_MIN_LEN 37
#define MAVLINK_MSG_ID_185_LEN 37
#define MAVLINK_MSG_ID_185_MIN_LEN 37

#define MAVLINK_MSG_ID_GNSS_FIX_CRC 219
#define MAVLINK_MSG_ID_185_CRC 219



#if MAVLINK_COMMAND_24BIT
#define MAVLINK_MESSAGE_INFO_GNSS_FIX { \
    185, \
    "GNSS_FIX", \
    14, \
    {  { "time_unix_usec", NULL, MAVLINK_TYPE_UINT64_T, 0, 0, offsetof(mavlink_gnss_fix_t, time_unix_usec) }, \
         { "time_utc_ms", NULL, MAVLINK_TYPE_UINT32_T, 0, 8, offsetof(mavlink_gnss_fix_t, time_utc_ms) }, \
         { "lat", NULL, MAVLINK_TYPE_INT32_T, 0, 12, offsetof(mavlink_gnss_fix_t, lat) }, \
         { "lon", NULL, MAVLINK_TYPE_INT32_T, 0, 16, offsetof(mavlink_gnss_fix_t, lon) }, \
         { "alt", NULL, MAVLINK_TYPE_INT32_T, 0, 20, offsetof(mavlink_gnss_fix_t, alt) }, \
         { "year", NULL, MAVLINK_TYPE_UINT16_T, 0, 24, offsetof(mavlink_gnss_fix_t, year) }, \
         { "hdop", NULL, MAVLINK_TYPE_UINT16_T, 0, 26, offsetof(mavlink_gnss_fix_t, hdop) }, \
         { "speed", NULL, MAVLINK_TYPE_UINT16_T, 0, 28, offsetof(mavlink_gnss_fix_t, speed) }, \
         { "course", NULL, MAVLINK_TYPE_UINT16_T, 0, 30, offsetof(mavlink_gnss_fix_t, course) }, \
         { "month", NULL, MAVLINK_TYPE_UINT8_T, 0, 32, offsetof(mavlink_gnss_fix_t, month) }, \
         { "day", NULL, MAVLINK_TYPE_UINT8_T, 0, 33, offsetof(mavlink_gnss_fix_t, day) }, \
         { "fix_quality", NULL, MAVLINK_TYPE_UINT8_T, 0, 34, offsetof(mavlink_gnss_fix_t, fix_quality) }, \
         { "satellites", NULL, MAVLINK_TYPE_UINT8_T, 0, 35, offsetof(mavlink_gnss_fix_t, satellites) }, \
         { "flags", NULL, MAVLINK_TYPE_UINT8_T, 0, 36, offsetof(mavlink_gnss_fix_t, flags) }, \
         } \
}
#else
#define MAVLINK_MESSAGE_INFO_GNSS_FIX { \
    "GNSS_FIX", \
    14, \
    {  { "time_unix_usec", NULL, MAVLINK_TYPE_UINT64_T, 0, 0, offsetof(mavlink_gnss_fix_t, time_unix_usec) }, \
         { "time_utc_ms", NULL, MAVLINK_TYPE_UINT32_T, 0, 8, offsetof(mavlink_gnss_fix_t, time_utc_ms) }, \
         { "lat", NULL, MAVLINK_TYPE_INT32_T, 0, 12, offsetof(mavlink_gnss_fix_t, lat) }, \
         { "lon", NULL, MAVLINK_TYPE_INT32_T, 0, 16, offsetof(mavlink_gnss_fix_t, lon) }, \
         { "alt", NULL, MAVLINK_TYPE_INT32_T, 0, 20, offsetof(mavlink_gnss_fix_t, alt) }, \
         { "year", NULL, MAVLINK_TYPE_UINT16_T, 0, 24, offsetof(mavlink_gnss_fix_t, year) }, \
         { "hdop", NULL, MAVLINK_TYPE_UINT16_T, 0, 26, offsetof(mavlink_gnss_fix_t, hdop) }, \
         { "speed", NULL, MAVLINK_TYPE_UINT16_T, 0, 28, offsetof(mavlink_gnss_fix_t, speed) }, \
         { "course", NULL, MAVLINK_TYPE_UINT16_T, 0, 30, offsetof(mavlink_gnss_fix_t, course) }, \
         { "month", NULL, MAVLINK_TYPE_UINT8_T, 0, 32, offsetof(mavlink_gnss_fix_t, month) }, \
         { "day", NULL, MAVLINK_TYPE_UINT8_T, 0, 33, offsetof(mavlink_gnss_fix_t, day) }, \
         { "fix_quality", NULL, MAVLINK_TYPE_UINT8_T, 0, 34, offsetof(mavlink_gnss_fix_t, fix_quality) }, \
         { "satellites", NULL, MAVLINK_TYPE_UINT8_T, 0, 35, offsetof(mavlink_gnss_fix_t, satellites) }, \
         { "flags", NULL, MAVLINK_TYPE_UINT8_T, 0, 36, offsetof(mavlink_gnss_fix_t, flags) }, \
         } \
}
#endif

/**
 * @brief Pack a gnss_fix message
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param msg The MAVLink message to compress the data into
 *
 * @param time_unix_usec [us] UTC time as UNIX epoch (0: date not known yet).
 * @param time_utc_ms [ms] UTC time of day (ms since 00:00:00).
 * @param lat [degE7] Latitude, north positive.
 * @param lon [degE7] Longitude, east positive.
 * @param alt [mm] Altitude above mean sea level.
 * @param year  UTC year (0: unknown).
 * @param hdop  HDOP x 100 (UINT16_MAX: unknown).
 * @param speed [cm/s] Ground speed (UINT16_MAX: unknown).
 * @param course [cdeg] Course over ground (UINT16_MAX: unknown).
 * @param month  UTC month 1..12 (0: unknown).
 * @param day  UTC day 1..31 (0: unknown).
 * @param fix_quality  GGA fix quality: 0 none, 1 GPS, 2 DGPS, 4 RTK fixed, 5 RTK float, 6 estimated.
 * @param satellites  Satellites used in the solution.
 * @param flags  Validity flags.
 * @return length of the message in bytes (excluding serial stream start sign)
 */
static inline uint16_t mavlink_msg_gnss_fix_pack(uint8_t system_id, uint8_t component_id, mavlink_message_t* msg,
                               uint64_t time_unix_usec, uint32_t time_utc_ms, int32_t lat, int32_t lon, int32_t alt, uint16_t year, uint16_t hdop, uint16_t speed, uint16_t course, uint8_t month, uint8_t day, uint8_t fix_quality, uint8_t satellites, uint8_t flags)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_GNSS_FIX_LEN];
    _mav_put_uint64_t(buf, 0, time_unix_usec);
    _mav_put_uint32_t(buf, 8, time_utc_ms);
    _mav_put_int32_t(buf, 12, lat);
    _mav_put_int32_t(buf, 16, lon);
    _mav_put_int32_t(buf, 20, alt);
    _mav_put_uint16_t(buf, 24, year);
    _mav_put_uint16_t(buf, 26, hdop);
    _mav_put_uint16_t(buf, 28, speed);
    _mav_put_uint16_t(buf, 30, course);
    _mav_put_uint8_t(buf, 32, month);
    _mav_put_uint8_t(buf, 33, day);
    _mav_put_uint8_t(buf, 34, fix_quality);
    _mav_put_uint8_t(buf, 35, satellites);
    _mav_put_uint8_t(buf, 36, flags);

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), buf, MAVLINK_MSG_ID_GNSS_FIX_LEN);
#else
    mavlink_gnss_fix_t packet;
    packet.time_unix_usec = time_unix_usec;
    packet.time_utc_ms = time_utc_ms;
    packet.lat = lat;
    packet.lon = lon;
    packet.alt = alt;
    packet.year = year;
    packet.hdop = hdop;
    packet.speed = speed;
    packet.course = course;
    packet.month = month;
    packet.day = day;
    packet.fix_quality = fix_quality;
    packet.satellites = satellites;
    packet.flags = flags;

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), &packet, MAVLINK_MSG_ID_GNSS_FIX_LEN);
#endif

    msg->msgid = MAVLINK_MSG_ID_GNSS_FIX;
    return mavlink_finalize_message(msg, system_id, component_id, MAVLINK_MSG_ID_GNSS_FIX_MIN_LEN, MAVLINK_MSG_ID_GNSS_FIX_LEN, MAVLINK_MSG_ID_GNSS_FIX_CRC);
}

/**
 * @brief Pack a gnss_fix message
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param status MAVLink status structure
 * @param msg The MAVLink message to compress the data into
 *
 * @param time_unix_usec [us] UTC time as UNIX epoch (0: date not known yet).
 * @param time_utc_ms [ms] UTC time of day (ms since 00:00:00).
 * @param lat [degE7] Latitude, north positive.
 * @param lon [degE7] Longitude, east positive.
 * @param alt [mm] Altitude above mean sea level.
 * @param year  UTC year (0: unknown).
 * @param hdop  HDOP x 100 (UINT16_MAX: unknown).
 * @param speed [cm/s] Ground speed (UINT16_MAX: unknown).
 * @param course [cdeg] Course over ground (UINT16_MAX: unknown).
 * @param month  UTC month 1..12 (0: unknown).
 * @param day  UTC day 1..31 (0: unknown).
 * @param fix_quality  GGA fix quality: 0 none, 1 GPS, 2 DGPS, 4 RTK fixed, 5 RTK float, 6 estimated.
 * @param satellites  Satellites used in the solution.
 * @param flags  Validity flags.
 * @return length of the message in bytes (excluding serial stream start sign)
 */
static inline uint16_t mavlink_msg_gnss_fix_pack_status(uint8_t system_id, uint8_t component_id, mavlink_status_t *_status, mavlink_message_t* msg,
                               uint64_t time_unix_usec, uint32_t time_utc_ms, int32_t lat, int32_t lon, int32_t alt, uint16_t year, uint16_t hdop, uint16_t speed, uint16_t course, uint8_t month, uint8_t day, uint8_t fix_quality, uint8_t satellites, uint8_t flags)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_GNSS_FIX_LEN];
    _mav_put_uint64_t(buf, 0, time_unix_usec);
    _mav_put_uint32_t(buf, 8, time_utc_ms);
    _mav_put_int32_t(buf, 12, lat);
    _mav_put_int32_t(buf, 16, lon);
    _mav_put_int32_t(buf, 20, alt);
    _mav_put_uint16_t(buf, 24, year);
    _mav_put_uint16_t(buf, 26, hdop);
    _mav_put_uint16_t(buf, 28, speed);
    _mav_put_uint16_t(buf, 30, course);
    _mav_put_uint8_t(buf, 32, month);
    _mav_put_uint8_t(buf, 33, day);
    _mav_put_uint8_t(buf, 34, fix_quality);
    _mav_put_uint8_t(buf, 35, satellites);
    _mav_put_uint8_t(buf, 36, flags);

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), buf, MAVLINK_MSG_ID_GNSS_FIX_LEN);
#else
    mavlink_gnss_fix_t packet;
    packet.time_unix_usec = time_unix_usec;
    packet.time_utc_ms = time_utc_ms;
    packet.lat = lat;
    packet.lon = lon;
    packet.alt = alt;
    packet.year = year;
    packet.hdop = hdop;
    packet.speed = speed;
    packet.course = course;
    packet.month = month;
    packet.day = day;
    packet.fix_quality = fix_quality;
    packet.satellites = satellites;
    packet.flags = flags;

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), &packet, MAVLINK_MSG_ID_GNSS_FIX_LEN);
#endif

    msg->msgid = MAVLINK_MSG_ID_GNSS_FIX;
#if MAVLINK_CRC_EXTRA
    return mavlink_finalize_message_buffer(msg, system_id, component_id, _status, MAVLINK_MSG_ID_GNSS_FIX_MIN_LEN, MAVLINK_MSG_ID_GNSS_FIX_LEN, MAVLINK_MSG_ID_GNSS_FIX_CRC);
#else
    return mavlink_finalize_message_buffer(msg, system_id, component_id, _status, MAVLINK_MSG_ID_GNSS_FIX_MIN_LEN, MAVLINK_MSG_ID_GNSS_FIX_LEN);
#endif
}

/**
 * @brief Pack a gnss_fix message on a channel
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param chan The MAVLink channel this message will be sent over
 * @param msg The MAVLink message to compress the data into
 * @param time_unix_usec [us] UTC time as UNIX epoch (0: date not known yet).
 * @param time_utc_ms [ms] UTC time of day (ms since 00:00:00).
 * @param lat [degE7] Latitude, north positive.
 * @param lon [degE7] Longitude, east positive.
 * @param alt [mm] Altitude above mean sea level.
 * @param year  UTC year (0: unknown).
 * @param hdop  HDOP x 100 (UINT16_MAX: unknown).
 * @param speed [cm/s] Ground speed (UINT16_MAX: unknown).
 * @param course [cdeg] Course over ground (UINT16_MAX: unknown).
 * @param month  UTC month 1..12 (0: unknown).
 * @param day  UTC day 1..31 (0: unknown).
 * @param fix_quality  GGA fix quality: 0 none, 1 GPS, 2 DGPS, 4 RTK fixed, 5 RTK float, 6 estimated.
 * @param satellites  Satellites used in the solution.
 * @param flags  Validity flags.
 * @return length of the message in bytes (excluding serial stream start sign)
 */
static inline uint16_t mavlink_msg_gnss_fix_pack_chan(uint8_t system_id, uint8_t component_id, uint8_t chan,
                               mavlink_message_t* msg,
                                   uint64_t time_unix_usec,uint32_t time_utc_ms,int32_t lat,int32_t lon,int32_t alt,uint16_t year,uint16_t hdop,uint16_t speed,uint16_t course,uint8_t month,uint8_t day,uint8_t fix_quality,uint8_t satellites,uint8_t flags)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_GNSS_FIX_LEN];
    _mav_put_uint64_t(buf, 0, time_unix_usec);
    _mav_put_uint32_t(buf, 8, time_utc_ms);
    _mav_put_int32_t(buf, 12, lat);
    _mav_put_int32_t(buf, 16, lon);
    _mav_put_int32_t(buf, 20, alt);
    _mav_put_uint16_t(buf, 24, year);
    _mav_put_uint16_t(buf, 26, hdop);
    _mav_put_uint16_t(buf, 28, speed);
    _mav_put_uint16_t(buf, 30, course);
    _mav_put_uint8_t(buf, 32, month);
    _mav_put_uint8_t(buf, 33, day);
    _mav_put_uint8_t(buf, 34, fix_quality);
    _mav_put_uint8_t(buf, 35, satellites);
    _mav_put_uint8_t(buf, 36, flags);

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), buf, MAVLINK_MSG_ID_GNSS_FIX_LEN);
#else
    mavlink_gnss_fix_t packet;
    packet.time_unix_usec = time_unix_usec;
    packet.time_utc_ms = time_utc_ms;
    packet.lat = lat;
    packet.lon = lon;
    packet.alt = alt;
    packet.year = year;
    packet.hdop = hdop;
    packet.speed = speed;
    packet.course = course;
    packet.month = month;
    packet.day = day;
    packet.fix_quality = fix_quality;
    packet.satellites = satellites;
    packet.flags = flags;

        memcpy(_MAV_PAYLOAD_NON_CONST(msg), &packet, MAVLINK_MSG_ID_GNSS_FIX_LEN);
#endif

    msg->msgid = MAVLINK_MSG_ID_GNSS_FIX;
    return mavlink_finalize_message_chan(msg, system_id, component_id, chan, MAVLINK_MSG_ID_GNSS_FIX_MIN_LEN, MAVLINK_MSG_ID_GNSS_FIX_LEN, MAVLINK_MSG_ID_GNSS_FIX_CRC);
}

/**
 * @brief Encode a gnss_fix struct
 *
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param msg The MAVLink message to compress the data into
 * @param gnss_fix C-struct to read the message contents from
 */
static inline uint16_t mavlink_msg_gnss_fix_encode(uint8_t system_id, uint8_t component_id, mavlink_message_t* msg, const mavlink_gnss_fix_t* gnss_fix)
{
    return mavlink_msg_gnss_fix_pack(system_id, component_id, msg, gnss_fix->time_unix_usec, gnss_fix->time_utc_ms, gnss_fix->lat, gnss_fix->lon, gnss_fix->alt, gnss_fix->year, gnss_fix->hdop, gnss_fix->speed, gnss_fix->course, gnss_fix->month, gnss_fix->day, gnss_fix->fix_quality, gnss_fix->satellites, gnss_fix->flags);
}

/**
 * @brief Encode a gnss_fix struct on a channel
 *
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param chan The MAVLink channel this message will be sent over
 * @param msg The MAVLink message to compress the data into
 * @param gnss_fix C-struct to read the message contents from
 */
static inline uint16_t mavlink_msg_gnss_fix_encode_chan(uint8_t system_id, uint8_t component_id, uint8_t chan, mavlink_message_t* msg, const mavlink_gnss_fix_t* gnss_fix)
{
    return mavlink_msg_gnss_fix_pack_chan(system_id, component_id, chan, msg, gnss_fix->time_unix_usec, gnss_fix->time_utc_ms, gnss_fix->lat, gnss_fix->lon, gnss_fix->alt, gnss_fix->year, gnss_fix->hdop, gnss_fix->speed, gnss_fix->course, gnss_fix->month, gnss_fix->day, gnss_fix->fix_quality, gnss_fix->satellites, gnss_fix->flags);
}

/**
 * @brief Encode a gnss_fix struct with provided status structure
 *
 * @param system_id ID of this system
 * @param component_id ID of this component (e.g. 200 for IMU)
 * @param status MAVLink status structure
 * @param msg The MAVLink message to compress the data into
 * @param gnss_fix C-struct to read the message contents from
 */
static inline uint16_t mavlink_msg_gnss_fix_encode_status(uint8_t system_id, uint8_t component_id, mavlink_status_t* _status, mavlink_message_t* msg, const mavlink_gnss_fix_t* gnss_fix)
{
    return mavlink_msg_gnss_fix_pack_status(system_id, component_id, _status, msg,  gnss_fix->time_unix_usec, gnss_fix->time_utc_ms, gnss_fix->lat, gnss_fix->lon, gnss_fix->alt, gnss_fix->year, gnss_fix->hdop, gnss_fix->speed, gnss_fix->course, gnss_fix->month, gnss_fix->day, gnss_fix->fix_quality, gnss_fix->satellites, gnss_fix->flags);
}

/**
 * @brief Send a gnss_fix message
 * @param chan MAVLink channel to send the message
 *
 * @param time_unix_usec [us] UTC time as UNIX epoch (0: date not known yet).
 * @param time_utc_ms [ms] UTC time of day (ms since 00:00:00).
 * @param lat [degE7] Latitude, north positive.
 * @param lon [degE7] Longitude, east positive.
 * @param alt [mm] Altitude above mean sea level.
 * @param year  UTC year (0: unknown).
 * @param hdop  HDOP x 100 (UINT16_MAX: unknown).
 * @param speed [cm/s] Ground speed (UINT16_MAX: unknown).
 * @param course [cdeg] Course over ground (UINT16_MAX: unknown).
 * @param month  UTC month 1..12 (0: unknown).
 * @param day  UTC day 1..31 (0: unknown).
 * @param fix_quality  GGA fix quality: 0 none, 1 GPS, 2 DGPS, 4 RTK fixed, 5 RTK float, 6 estimated.
 * @param satellites  Satellites used in the solution.
 * @param flags  Validity flags.
 */
#ifdef MAVLINK_USE_CONVENIENCE_FUNCTIONS

static inline void mavlink_msg_gnss_fix_send(mavlink_channel_t chan, uint64_t time_unix_usec, uint32_t time_utc_ms, int32_t lat, int32_t lon, int32_t alt, uint16_t year, uint16_t hdop, uint16_t speed, uint16_t course, uint8_t month, uint8_t day, uint8_t fix_quality, uint8_t satellites, uint8_t flags)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char buf[MAVLINK_MSG_ID_GNSS_FIX_LEN];
    _mav_put_uint64_t(buf, 0, time_unix_usec);
    _mav_put_uint32_t(buf, 8, time_utc_ms);
    _mav_put_int32_t(buf, 12, lat);
    _mav_put_int32_t(buf, 16, lon);
    _mav_put_int32_t(buf, 20, alt);
    _mav_put_uint16_t(buf, 24, year);
    _mav_put_uint16_t(buf, 26, hdop);
    _mav_put_uint16_t(buf, 28, speed);
    _mav_put_uint16_t(buf, 30, course);
    _mav_put_uint8_t(buf, 32, month);
    _mav_put_uint8_t(buf, 33, day);
    _mav_put_uint8_t(buf, 34, fix_quality);
    _mav_put_uint8_t(buf, 35, satellites);
    _mav_put_uint8_t(buf, 36, flags);

    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_GNSS_FIX, buf, MAVLINK_MSG_ID_GNSS_FIX_MIN_LEN, MAVLINK_MSG_ID_GNSS_FIX_LEN, MAVLINK_MSG_ID_GNSS_FIX_CRC);
#else
    mavlink_gnss_fix_t packet;
    packet.time_unix_usec = time_unix_usec;
    packet.time_utc_ms = time_utc_ms;
    packet.lat = lat;
    packet.lon = lon;
    packet.alt = alt;
    packet.year = year;
    packet.hdop = hdop;
    packet.speed = speed;
    packet.course = course;
    packet.month = month;
    packet.day = day;
    packet.fix_quality = fix_quality;
    packet.satellites = satellites;
    packet.flags = flags;

    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_GNSS_FIX, (const char *)&packet, MAVLINK_MSG_ID_GNSS_FIX_MIN_LEN, MAVLINK_MSG_ID_GNSS_FIX_LEN, MAVLINK_MSG_ID_GNSS_FIX_CRC);
#endif
}

/**
 * @brief Send a gnss_fix message
 * @param chan MAVLink channel to send the message
 * @param struct The MAVLink struct to serialize
 */
static inline void mavlink_msg_gnss_fix_send_struct(mavlink_channel_t chan, const mavlink_gnss_fix_t* gnss_fix)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    mavlink_msg_gnss_fix_send(chan, gnss_fix->time_unix_usec, gnss_fix->time_utc_ms, gnss_fix->lat, gnss_fix->lon, gnss_fix->alt, gnss_fix->year, gnss_fix->hdop, gnss_fix->speed, gnss_fix->course, gnss_fix->month, gnss_fix->day, gnss_fix->fix_quality, gnss_fix->satellites, gnss_fix->flags);
#else
    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_GNSS_FIX, (const char *)gnss_fix, MAVLINK_MSG_ID_GNSS_FIX_MIN_LEN, MAVLINK_MSG_ID_GNSS_FIX_LEN, MAVLINK_MSG_ID_GNSS_FIX_CRC);
#endif
}

#if MAVLINK_MSG_ID_GNSS_FIX_LEN <= MAVLINK_MAX_PAYLOAD_LEN
/*
  This variant of _send() can be used to save stack space by reusing
  memory from the receive buffer.  The caller provides a
  mavlink_message_t which is the size of a full mavlink message. This
  is usually the receive buffer for the channel, and allows a reply to an
  incoming message with minimum stack space usage.
 */
static inline void mavlink_msg_gnss_fix_send_buf(mavlink_message_t *msgbuf, mavlink_channel_t chan,  uint64_t time_unix_usec, uint32_t time_utc_ms, int32_t lat, int32_t lon, int32_t alt, uint16_t year, uint16_t hdop, uint16_t speed, uint16_t course, uint8_t month, uint8_t day, uint8_t fix_quality, uint8_t satellites, uint8_t flags)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    char *buf = (char *)msgbuf;
    _mav_put_uint64_t(buf, 0, time_unix_usec);
    _mav_put_uint32_t(buf, 8, time_utc_ms);
    _mav_put_int32_t(buf, 12, lat);
    _mav_put_int32_t(buf, 16, lon);
    _mav_put_int32_t(buf, 20, alt);
    _mav_put_uint16_t(buf, 24, year);
    _mav_put_uint16_t(buf, 26, hdop);
    _mav_put_uint16_t(buf, 28, speed);
    _mav_put_uint16_t(buf, 30, course);
    _mav_put_uint8_t(buf, 32, month);
    _mav_put_uint8_t(buf, 33, day);
    _mav_put_uint8_t(buf, 34, fix_quality);
    _mav_put_uint8_t(buf, 35, satellites);
    _mav_put_uint8_t(buf, 36, flags);

    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_GNSS_FIX, buf, MAVLINK_MSG_ID_GNSS_FIX_MIN_LEN, MAVLINK_MSG_ID_GNSS_FIX_LEN, MAVLINK_MSG_ID_GNSS_FIX_CRC);
#else
    mavlink_gnss_fix_t *packet = (mavlink_gnss_fix_t *)msgbuf;
    packet->time_unix_usec = time_unix_usec;
    packet->time_utc_ms = time_utc_ms;
    packet->lat = lat;
    packet->lon = lon;
    packet->alt = alt;
    packet->year = year;
    packet->hdop = hdop;
    packet->speed = speed;
    packet->course = course;
    packet->month = month;
    packet->day = day;
    packet->fix_quality = fix_quality;
    packet->satellites = satellites;
    packet->flags = flags;

    _mav_finalize_message_chan_send(chan, MAVLINK_MSG_ID_GNSS_FIX, (const char *)packet, MAVLINK_MSG_ID_GNSS_FIX_MIN_LEN, MAVLINK_MSG_ID_GNSS_FIX_LEN, MAVLINK_MSG_ID_GNSS_FIX_CRC);
#endif
}
#endif

#endif

// MESSAGE GNSS_FIX UNPACKING


/**
 * @brief Get field time_unix_usec from gnss_fix message
 *
 * @return [us] UTC time as UNIX epoch (0: date not known yet).
 */
static inline uint64_t mavlink_msg_gnss_fix_get_time_unix_usec(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint64_t(msg,  0);
}

/**
 * @brief Get field time_utc_ms from gnss_fix message
 *
 * @return [ms] UTC time of day (ms since 00:00:00).
 */
static inline uint32_t mavlink_msg_gnss_fix_get_time_utc_ms(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint32_t(msg,  8);
}

/**
 * @brief Get field lat from gnss_fix message
 *
 * @return [degE7] Latitude, north positive.
 */
static inline int32_t mavlink_msg_gnss_fix_get_lat(const mavlink_message_t* msg)
{
    return _MAV_RETURN_int32_t(msg,  12);
}

/**
 * @brief Get field lon from gnss_fix message
 *
 * @return [degE7] Longitude, east positive.
 */
static inline int32_t mavlink_msg_gnss_fix_get_lon(const mavlink_message_t* msg)
{
    return _MAV_RETURN_int32_t(msg,  16);
}

/**
 * @brief Get field alt from gnss_fix message
 *
 * @return [mm] Altitude above mean sea level.
 */
static inline int32_t mavlink_msg_gnss_fix_get_alt(const mavlink_message_t* msg)
{
    return _MAV_RETURN_int32_t(msg,  20);
}

/**
 * @brief Get field year from gnss_fix message
 *
 * @return  UTC year (0: unknown).
 */
static inline uint16_t mavlink_msg_gnss_fix_get_year(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint16_t(msg,  24);
}

/**
 * @brief Get field hdop from gnss_fix message
 *
 * @return  HDOP x 100 (UINT16_MAX: unknown).
 */
static inline uint16_t mavlink_msg_gnss_fix_get_hdop(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint16_t(msg,  26);
}

/**
 * @brief Get field speed from gnss_fix message
 *
 * @return [cm/s] Ground speed (UINT16_MAX: unknown).
 */
static inline uint16_t mavlink_msg_gnss_fix_get_speed(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint16_t(msg,  28);
}

/**
 * @brief Get field course from gnss_fix message
 *
 * @return [cdeg] Course over ground (UINT16_MAX: unknown).
 */
static inline uint16_t mavlink_msg_gnss_fix_get_course(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint16_t(msg,  30);
}

/**
 * @brief Get field month from gnss_fix message
 *
 * @return  UTC month 1..12 (0: unknown).
 */
static inline uint8_t mavlink_msg_gnss_fix_get_month(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  32);
}

/**
 * @brief Get field day from gnss_fix message
 *
 * @return  UTC day 1..31 (0: unknown).
 */
static inline uint8_t mavlink_msg_gnss_fix_get_day(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  33);
}

/**
 * @brief Get field fix_quality from gnss_fix message
 *
 * @return  GGA fix quality: 0 none, 1 GPS, 2 DGPS, 4 RTK fixed, 5 RTK float, 6 estimated.
 */
static inline uint8_t mavlink_msg_gnss_fix_get_fix_quality(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  34);
}

/**
 * @brief Get field satellites from gnss_fix message
 *
 * @return  Satellites used in the solution.
 */
static inline uint8_t mavlink_msg_gnss_fix_get_satellites(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  35);
}

/**
 * @brief Get field flags from gnss_fix message
 *
 * @return  Validity flags.
 */
static inline uint8_t mavlink_msg_gnss_fix_get_flags(const mavlink_message_t* msg)
{
    return _MAV_RETURN_uint8_t(msg,  36);
}

/**
 * @brief Decode a gnss_fix message into a struct
 *
 * @param msg The message to decode
 * @param gnss_fix C-struct to decode the message contents into
 */
static inline void mavlink_msg_gnss_fix_decode(const mavlink_message_t* msg, mavlink_gnss_fix_t* gnss_fix)
{
#if MAVLINK_NEED_BYTE_SWAP || !MAVLINK_ALIGNED_FIELDS
    gnss_fix->time_unix_usec = mavlink_msg_gnss_fix_get_time_unix_usec(msg);
    gnss_fix->time_utc_ms = mavlink_msg_gnss_fix_get_time_utc_ms(msg);
    gnss_fix->lat = mavlink_msg_gnss_fix_get_lat(msg);
    gnss_fix->lon = mavlink_msg_gnss_fix_get_lon(msg);
    gnss_fix->alt = mavlink_msg_gnss_fix_get_alt(msg);
    gnss_fix->year = mavlink_msg_gnss_fix_get_year(msg);
    gnss_fix->hdop = mavlink_msg_gnss_fix_get_hdop(msg);
    gnss_fix->speed = mavlink_msg_gnss_fix_get_speed(msg);
    gnss_fix->course = mavlink_msg_gnss_fix_get_course(msg);
    gnss_fix->month = mavlink_msg_gnss_fix_get_month(msg);
    gnss_fix->day = mavlink_msg_gnss_fix_get_day(msg);
    gnss_fix->fix_quality = mavlink_msg_gnss_fix_get_fix_quality(msg);
    gnss_fix->satellites = mavlink_msg_gnss_fix_get_satellites(msg);
    gnss_fix->flags = mavlink_msg_gnss_fix_get_flags(msg);
#else
        uint8_t len = msg->len < MAVLINK_MSG_ID_GNSS_FIX_LEN? msg->len : MAVLINK_MSG_ID_GNSS_FIX_LEN;
        memset(gnss_fix, 0, MAVLINK_MSG_ID_GNSS_FIX_LEN);
    memcpy(gnss_fix, _MAV_PAYLOAD(msg), len);
#endif
}
