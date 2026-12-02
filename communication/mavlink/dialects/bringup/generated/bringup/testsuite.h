/** @file
 *    @brief MAVLink comm protocol testsuite generated from bringup.xml
 *    @see https://mavlink.io/en/
 */
#pragma once
#ifndef BRINGUP_TESTSUITE_H
#define BRINGUP_TESTSUITE_H

#ifdef __cplusplus
extern "C" {
#endif

#ifndef MAVLINK_TEST_ALL
#define MAVLINK_TEST_ALL
static void mavlink_test_common_subset(uint8_t, uint8_t, mavlink_message_t *last_msg);
static void mavlink_test_bringup(uint8_t, uint8_t, mavlink_message_t *last_msg);

static void mavlink_test_all(uint8_t system_id, uint8_t component_id, mavlink_message_t *last_msg)
{
    mavlink_test_common_subset(system_id, component_id, last_msg);
    mavlink_test_bringup(system_id, component_id, last_msg);
}
#endif

#include "../common_subset/testsuite.h"


static void mavlink_test_bringup_status(uint8_t system_id, uint8_t component_id, mavlink_message_t *last_msg)
{
#ifdef MAVLINK_STATUS_FLAG_OUT_MAVLINK1
    mavlink_status_t *status = mavlink_get_channel_status(MAVLINK_COMM_0);
        if ((status->flags & MAVLINK_STATUS_FLAG_OUT_MAVLINK1) && MAVLINK_MSG_ID_BRINGUP_STATUS >= 256) {
            return;
        }
#endif
    mavlink_message_t msg;
        uint8_t buffer[MAVLINK_MAX_PACKET_LEN];
        uint16_t i;
    mavlink_bringup_status_t packet_in = {
        963497464,963497672,963497880,963498088,53,120,187,254
    };
    mavlink_bringup_status_t packet1, packet2;
        memset(&packet1, 0, sizeof(packet1));
        packet1.time_boot_ms = packet_in.time_boot_ms;
        packet1.gnss_rx_bytes = packet_in.gnss_rx_bytes;
        packet1.gnss_tx_bytes = packet_in.gnss_tx_bytes;
        packet1.gnss_baudrate = packet_in.gnss_baudrate;
        packet1.gnss_state = packet_in.gnss_state;
        packet1.gcs_port = packet_in.gcs_port;
        packet1.gnss_port = packet_in.gnss_port;
        packet1.serial_count = packet_in.serial_count;
        
        
#ifdef MAVLINK_STATUS_FLAG_OUT_MAVLINK1
        if (status->flags & MAVLINK_STATUS_FLAG_OUT_MAVLINK1) {
           // cope with extensions
           memset(MAVLINK_MSG_ID_BRINGUP_STATUS_MIN_LEN + (char *)&packet1, 0, sizeof(packet1)-MAVLINK_MSG_ID_BRINGUP_STATUS_MIN_LEN);
        }
#endif
        memset(&packet2, 0, sizeof(packet2));
    mavlink_msg_bringup_status_encode(system_id, component_id, &msg, &packet1);
    mavlink_msg_bringup_status_decode(&msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);

        memset(&packet2, 0, sizeof(packet2));
    mavlink_msg_bringup_status_pack(system_id, component_id, &msg , packet1.time_boot_ms , packet1.gnss_rx_bytes , packet1.gnss_tx_bytes , packet1.gnss_baudrate , packet1.gnss_state , packet1.gcs_port , packet1.gnss_port , packet1.serial_count );
    mavlink_msg_bringup_status_decode(&msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);

        memset(&packet2, 0, sizeof(packet2));
    mavlink_msg_bringup_status_pack_chan(system_id, component_id, MAVLINK_COMM_0, &msg , packet1.time_boot_ms , packet1.gnss_rx_bytes , packet1.gnss_tx_bytes , packet1.gnss_baudrate , packet1.gnss_state , packet1.gcs_port , packet1.gnss_port , packet1.serial_count );
    mavlink_msg_bringup_status_decode(&msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);

        memset(&packet2, 0, sizeof(packet2));
        mavlink_msg_to_send_buffer(buffer, &msg);
        for (i=0; i<mavlink_msg_get_send_buffer_length(&msg); i++) {
            comm_send_ch(MAVLINK_COMM_0, buffer[i]);
        }
    mavlink_msg_bringup_status_decode(last_msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);
        
        memset(&packet2, 0, sizeof(packet2));
    mavlink_msg_bringup_status_send(MAVLINK_COMM_1 , packet1.time_boot_ms , packet1.gnss_rx_bytes , packet1.gnss_tx_bytes , packet1.gnss_baudrate , packet1.gnss_state , packet1.gcs_port , packet1.gnss_port , packet1.serial_count );
    mavlink_msg_bringup_status_decode(last_msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);

#ifdef MAVLINK_HAVE_GET_MESSAGE_INFO
    MAVLINK_ASSERT(mavlink_get_message_info_by_name("BRINGUP_STATUS") != NULL);
    MAVLINK_ASSERT(mavlink_get_message_info_by_id(MAVLINK_MSG_ID_BRINGUP_STATUS) != NULL);
#endif
}

static void mavlink_test_serial_loopback_status(uint8_t system_id, uint8_t component_id, mavlink_message_t *last_msg)
{
#ifdef MAVLINK_STATUS_FLAG_OUT_MAVLINK1
    mavlink_status_t *status = mavlink_get_channel_status(MAVLINK_COMM_0);
        if ((status->flags & MAVLINK_STATUS_FLAG_OUT_MAVLINK1) && MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS >= 256) {
            return;
        }
#endif
    mavlink_message_t msg;
        uint8_t buffer[MAVLINK_MAX_PACKET_LEN];
        uint16_t i;
    mavlink_serial_loopback_status_t packet_in = {
        { 963497464, 963497465, 963497466, 963497467, 963497468, 963497469, 963497470, 963497471, 963497472, 963497473, 963497474, 963497475 },{ 963499960, 963499961, 963499962, 963499963, 963499964, 963499965, 963499966, 963499967, 963499968, 963499969, 963499970, 963499971 },22227,22331,49,{ 116, 117, 118, 119, 120, 121, 122, 123, 124, 125, 126, 127 },{ 152, 153, 154, 155, 156, 157, 158, 159, 160, 161, 162, 163 }
    };
    mavlink_serial_loopback_status_t packet1, packet2;
        memset(&packet1, 0, sizeof(packet1));
        packet1.ok_mask = packet_in.ok_mask;
        packet1.tested_mask = packet_in.tested_mask;
        packet1.port_count = packet_in.port_count;
        
        mav_array_memcpy(packet1.pass_count, packet_in.pass_count, sizeof(uint32_t)*12);
        mav_array_memcpy(packet1.fail_count, packet_in.fail_count, sizeof(uint32_t)*12);
        mav_array_memcpy(packet1.role, packet_in.role, sizeof(uint8_t)*12);
        mav_array_memcpy(packet1.result, packet_in.result, sizeof(uint8_t)*12);
        
#ifdef MAVLINK_STATUS_FLAG_OUT_MAVLINK1
        if (status->flags & MAVLINK_STATUS_FLAG_OUT_MAVLINK1) {
           // cope with extensions
           memset(MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS_MIN_LEN + (char *)&packet1, 0, sizeof(packet1)-MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS_MIN_LEN);
        }
#endif
        memset(&packet2, 0, sizeof(packet2));
    mavlink_msg_serial_loopback_status_encode(system_id, component_id, &msg, &packet1);
    mavlink_msg_serial_loopback_status_decode(&msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);

        memset(&packet2, 0, sizeof(packet2));
    mavlink_msg_serial_loopback_status_pack(system_id, component_id, &msg , packet1.pass_count , packet1.fail_count , packet1.ok_mask , packet1.tested_mask , packet1.port_count , packet1.role , packet1.result );
    mavlink_msg_serial_loopback_status_decode(&msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);

        memset(&packet2, 0, sizeof(packet2));
    mavlink_msg_serial_loopback_status_pack_chan(system_id, component_id, MAVLINK_COMM_0, &msg , packet1.pass_count , packet1.fail_count , packet1.ok_mask , packet1.tested_mask , packet1.port_count , packet1.role , packet1.result );
    mavlink_msg_serial_loopback_status_decode(&msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);

        memset(&packet2, 0, sizeof(packet2));
        mavlink_msg_to_send_buffer(buffer, &msg);
        for (i=0; i<mavlink_msg_get_send_buffer_length(&msg); i++) {
            comm_send_ch(MAVLINK_COMM_0, buffer[i]);
        }
    mavlink_msg_serial_loopback_status_decode(last_msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);
        
        memset(&packet2, 0, sizeof(packet2));
    mavlink_msg_serial_loopback_status_send(MAVLINK_COMM_1 , packet1.pass_count , packet1.fail_count , packet1.ok_mask , packet1.tested_mask , packet1.port_count , packet1.role , packet1.result );
    mavlink_msg_serial_loopback_status_decode(last_msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);

#ifdef MAVLINK_HAVE_GET_MESSAGE_INFO
    MAVLINK_ASSERT(mavlink_get_message_info_by_name("SERIAL_LOOPBACK_STATUS") != NULL);
    MAVLINK_ASSERT(mavlink_get_message_info_by_id(MAVLINK_MSG_ID_SERIAL_LOOPBACK_STATUS) != NULL);
#endif
}

static void mavlink_test_io_status(uint8_t system_id, uint8_t component_id, mavlink_message_t *last_msg)
{
#ifdef MAVLINK_STATUS_FLAG_OUT_MAVLINK1
    mavlink_status_t *status = mavlink_get_channel_status(MAVLINK_COMM_0);
        if ((status->flags & MAVLINK_STATUS_FLAG_OUT_MAVLINK1) && MAVLINK_MSG_ID_IO_STATUS >= 256) {
            return;
        }
#endif
    mavlink_message_t msg;
        uint8_t buffer[MAVLINK_MAX_PACKET_LEN];
        uint16_t i;
    mavlink_io_status_t packet_in = {
        963497464,963497672,963497880,41,108,175
    };
    mavlink_io_status_t packet1, packet2;
        memset(&packet1, 0, sizeof(packet1));
        packet1.time_boot_ms = packet_in.time_boot_ms;
        packet1.input_mask = packet_in.input_mask;
        packet1.output_mask = packet_in.output_mask;
        packet1.input_count = packet_in.input_count;
        packet1.output_count = packet_in.output_count;
        packet1.output_state = packet_in.output_state;
        
        
#ifdef MAVLINK_STATUS_FLAG_OUT_MAVLINK1
        if (status->flags & MAVLINK_STATUS_FLAG_OUT_MAVLINK1) {
           // cope with extensions
           memset(MAVLINK_MSG_ID_IO_STATUS_MIN_LEN + (char *)&packet1, 0, sizeof(packet1)-MAVLINK_MSG_ID_IO_STATUS_MIN_LEN);
        }
#endif
        memset(&packet2, 0, sizeof(packet2));
    mavlink_msg_io_status_encode(system_id, component_id, &msg, &packet1);
    mavlink_msg_io_status_decode(&msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);

        memset(&packet2, 0, sizeof(packet2));
    mavlink_msg_io_status_pack(system_id, component_id, &msg , packet1.time_boot_ms , packet1.input_mask , packet1.output_mask , packet1.input_count , packet1.output_count , packet1.output_state );
    mavlink_msg_io_status_decode(&msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);

        memset(&packet2, 0, sizeof(packet2));
    mavlink_msg_io_status_pack_chan(system_id, component_id, MAVLINK_COMM_0, &msg , packet1.time_boot_ms , packet1.input_mask , packet1.output_mask , packet1.input_count , packet1.output_count , packet1.output_state );
    mavlink_msg_io_status_decode(&msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);

        memset(&packet2, 0, sizeof(packet2));
        mavlink_msg_to_send_buffer(buffer, &msg);
        for (i=0; i<mavlink_msg_get_send_buffer_length(&msg); i++) {
            comm_send_ch(MAVLINK_COMM_0, buffer[i]);
        }
    mavlink_msg_io_status_decode(last_msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);
        
        memset(&packet2, 0, sizeof(packet2));
    mavlink_msg_io_status_send(MAVLINK_COMM_1 , packet1.time_boot_ms , packet1.input_mask , packet1.output_mask , packet1.input_count , packet1.output_count , packet1.output_state );
    mavlink_msg_io_status_decode(last_msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);

#ifdef MAVLINK_HAVE_GET_MESSAGE_INFO
    MAVLINK_ASSERT(mavlink_get_message_info_by_name("IO_STATUS") != NULL);
    MAVLINK_ASSERT(mavlink_get_message_info_by_id(MAVLINK_MSG_ID_IO_STATUS) != NULL);
#endif
}

static void mavlink_test_output_set(uint8_t system_id, uint8_t component_id, mavlink_message_t *last_msg)
{
#ifdef MAVLINK_STATUS_FLAG_OUT_MAVLINK1
    mavlink_status_t *status = mavlink_get_channel_status(MAVLINK_COMM_0);
        if ((status->flags & MAVLINK_STATUS_FLAG_OUT_MAVLINK1) && MAVLINK_MSG_ID_OUTPUT_SET >= 256) {
            return;
        }
#endif
    mavlink_message_t msg;
        uint8_t buffer[MAVLINK_MAX_PACKET_LEN];
        uint16_t i;
    mavlink_output_set_t packet_in = {
        963497464,963497672,29,96
    };
    mavlink_output_set_t packet1, packet2;
        memset(&packet1, 0, sizeof(packet1));
        packet1.mask = packet_in.mask;
        packet1.value = packet_in.value;
        packet1.target_system = packet_in.target_system;
        packet1.target_component = packet_in.target_component;
        
        
#ifdef MAVLINK_STATUS_FLAG_OUT_MAVLINK1
        if (status->flags & MAVLINK_STATUS_FLAG_OUT_MAVLINK1) {
           // cope with extensions
           memset(MAVLINK_MSG_ID_OUTPUT_SET_MIN_LEN + (char *)&packet1, 0, sizeof(packet1)-MAVLINK_MSG_ID_OUTPUT_SET_MIN_LEN);
        }
#endif
        memset(&packet2, 0, sizeof(packet2));
    mavlink_msg_output_set_encode(system_id, component_id, &msg, &packet1);
    mavlink_msg_output_set_decode(&msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);

        memset(&packet2, 0, sizeof(packet2));
    mavlink_msg_output_set_pack(system_id, component_id, &msg , packet1.mask , packet1.value , packet1.target_system , packet1.target_component );
    mavlink_msg_output_set_decode(&msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);

        memset(&packet2, 0, sizeof(packet2));
    mavlink_msg_output_set_pack_chan(system_id, component_id, MAVLINK_COMM_0, &msg , packet1.mask , packet1.value , packet1.target_system , packet1.target_component );
    mavlink_msg_output_set_decode(&msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);

        memset(&packet2, 0, sizeof(packet2));
        mavlink_msg_to_send_buffer(buffer, &msg);
        for (i=0; i<mavlink_msg_get_send_buffer_length(&msg); i++) {
            comm_send_ch(MAVLINK_COMM_0, buffer[i]);
        }
    mavlink_msg_output_set_decode(last_msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);
        
        memset(&packet2, 0, sizeof(packet2));
    mavlink_msg_output_set_send(MAVLINK_COMM_1 , packet1.mask , packet1.value , packet1.target_system , packet1.target_component );
    mavlink_msg_output_set_decode(last_msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);

#ifdef MAVLINK_HAVE_GET_MESSAGE_INFO
    MAVLINK_ASSERT(mavlink_get_message_info_by_name("OUTPUT_SET") != NULL);
    MAVLINK_ASSERT(mavlink_get_message_info_by_id(MAVLINK_MSG_ID_OUTPUT_SET) != NULL);
#endif
}

static void mavlink_test_imu_data(uint8_t system_id, uint8_t component_id, mavlink_message_t *last_msg)
{
#ifdef MAVLINK_STATUS_FLAG_OUT_MAVLINK1
    mavlink_status_t *status = mavlink_get_channel_status(MAVLINK_COMM_0);
        if ((status->flags & MAVLINK_STATUS_FLAG_OUT_MAVLINK1) && MAVLINK_MSG_ID_IMU_DATA >= 256) {
            return;
        }
#endif
    mavlink_message_t msg;
        uint8_t buffer[MAVLINK_MAX_PACKET_LEN];
        uint16_t i;
    mavlink_imu_data_t packet_in = {
        963497464,963497672,963497880,{ 101.0, 102.0, 103.0 },{ 185.0, 186.0, 187.0 },269.0,19315,19419,137,204,15,82,{ 149, 150, 151, 152, 153, 154, 155, 156, 157, 158, 159, 160, 161, 162, 163, 164, 165, 166, 167, 168, 169, 170, 171, 172, 173, 174, 175, 176, 177, 178, 179, 180, 181, 182, 183, 184, 185, 186, 187, 188, 189, 190, 191, 192, 193, 194, 195, 196 }
    };
    mavlink_imu_data_t packet1, packet2;
        memset(&packet1, 0, sizeof(packet1));
        packet1.time_boot_ms = packet_in.time_boot_ms;
        packet1.frame_count = packet_in.frame_count;
        packet1.error_count = packet_in.error_count;
        packet1.temperature = packet_in.temperature;
        packet1.status = packet_in.status;
        packet1.rate_hz = packet_in.rate_hz;
        packet1.imu_id = packet_in.imu_id;
        packet1.imu_type = packet_in.imu_type;
        packet1.flags = packet_in.flags;
        packet1.raw_len = packet_in.raw_len;
        
        mav_array_memcpy(packet1.gyro, packet_in.gyro, sizeof(float)*3);
        mav_array_memcpy(packet1.accel, packet_in.accel, sizeof(float)*3);
        mav_array_memcpy(packet1.raw, packet_in.raw, sizeof(uint8_t)*48);
        
#ifdef MAVLINK_STATUS_FLAG_OUT_MAVLINK1
        if (status->flags & MAVLINK_STATUS_FLAG_OUT_MAVLINK1) {
           // cope with extensions
           memset(MAVLINK_MSG_ID_IMU_DATA_MIN_LEN + (char *)&packet1, 0, sizeof(packet1)-MAVLINK_MSG_ID_IMU_DATA_MIN_LEN);
        }
#endif
        memset(&packet2, 0, sizeof(packet2));
    mavlink_msg_imu_data_encode(system_id, component_id, &msg, &packet1);
    mavlink_msg_imu_data_decode(&msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);

        memset(&packet2, 0, sizeof(packet2));
    mavlink_msg_imu_data_pack(system_id, component_id, &msg , packet1.time_boot_ms , packet1.frame_count , packet1.error_count , packet1.gyro , packet1.accel , packet1.temperature , packet1.status , packet1.rate_hz , packet1.imu_id , packet1.imu_type , packet1.flags , packet1.raw_len , packet1.raw );
    mavlink_msg_imu_data_decode(&msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);

        memset(&packet2, 0, sizeof(packet2));
    mavlink_msg_imu_data_pack_chan(system_id, component_id, MAVLINK_COMM_0, &msg , packet1.time_boot_ms , packet1.frame_count , packet1.error_count , packet1.gyro , packet1.accel , packet1.temperature , packet1.status , packet1.rate_hz , packet1.imu_id , packet1.imu_type , packet1.flags , packet1.raw_len , packet1.raw );
    mavlink_msg_imu_data_decode(&msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);

        memset(&packet2, 0, sizeof(packet2));
        mavlink_msg_to_send_buffer(buffer, &msg);
        for (i=0; i<mavlink_msg_get_send_buffer_length(&msg); i++) {
            comm_send_ch(MAVLINK_COMM_0, buffer[i]);
        }
    mavlink_msg_imu_data_decode(last_msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);
        
        memset(&packet2, 0, sizeof(packet2));
    mavlink_msg_imu_data_send(MAVLINK_COMM_1 , packet1.time_boot_ms , packet1.frame_count , packet1.error_count , packet1.gyro , packet1.accel , packet1.temperature , packet1.status , packet1.rate_hz , packet1.imu_id , packet1.imu_type , packet1.flags , packet1.raw_len , packet1.raw );
    mavlink_msg_imu_data_decode(last_msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);

#ifdef MAVLINK_HAVE_GET_MESSAGE_INFO
    MAVLINK_ASSERT(mavlink_get_message_info_by_name("IMU_DATA") != NULL);
    MAVLINK_ASSERT(mavlink_get_message_info_by_id(MAVLINK_MSG_ID_IMU_DATA) != NULL);
#endif
}

static void mavlink_test_gnss_fix(uint8_t system_id, uint8_t component_id, mavlink_message_t *last_msg)
{
#ifdef MAVLINK_STATUS_FLAG_OUT_MAVLINK1
    mavlink_status_t *status = mavlink_get_channel_status(MAVLINK_COMM_0);
        if ((status->flags & MAVLINK_STATUS_FLAG_OUT_MAVLINK1) && MAVLINK_MSG_ID_GNSS_FIX >= 256) {
            return;
        }
#endif
    mavlink_message_t msg;
        uint8_t buffer[MAVLINK_MAX_PACKET_LEN];
        uint16_t i;
    mavlink_gnss_fix_t packet_in = {
        93372036854775807ULL,963497880,963498088,963498296,963498504,18483,18587,18691,18795,101,168,235,46,113
    };
    mavlink_gnss_fix_t packet1, packet2;
        memset(&packet1, 0, sizeof(packet1));
        packet1.time_unix_usec = packet_in.time_unix_usec;
        packet1.time_utc_ms = packet_in.time_utc_ms;
        packet1.lat = packet_in.lat;
        packet1.lon = packet_in.lon;
        packet1.alt = packet_in.alt;
        packet1.year = packet_in.year;
        packet1.hdop = packet_in.hdop;
        packet1.speed = packet_in.speed;
        packet1.course = packet_in.course;
        packet1.month = packet_in.month;
        packet1.day = packet_in.day;
        packet1.fix_quality = packet_in.fix_quality;
        packet1.satellites = packet_in.satellites;
        packet1.flags = packet_in.flags;
        
        
#ifdef MAVLINK_STATUS_FLAG_OUT_MAVLINK1
        if (status->flags & MAVLINK_STATUS_FLAG_OUT_MAVLINK1) {
           // cope with extensions
           memset(MAVLINK_MSG_ID_GNSS_FIX_MIN_LEN + (char *)&packet1, 0, sizeof(packet1)-MAVLINK_MSG_ID_GNSS_FIX_MIN_LEN);
        }
#endif
        memset(&packet2, 0, sizeof(packet2));
    mavlink_msg_gnss_fix_encode(system_id, component_id, &msg, &packet1);
    mavlink_msg_gnss_fix_decode(&msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);

        memset(&packet2, 0, sizeof(packet2));
    mavlink_msg_gnss_fix_pack(system_id, component_id, &msg , packet1.time_unix_usec , packet1.time_utc_ms , packet1.lat , packet1.lon , packet1.alt , packet1.year , packet1.hdop , packet1.speed , packet1.course , packet1.month , packet1.day , packet1.fix_quality , packet1.satellites , packet1.flags );
    mavlink_msg_gnss_fix_decode(&msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);

        memset(&packet2, 0, sizeof(packet2));
    mavlink_msg_gnss_fix_pack_chan(system_id, component_id, MAVLINK_COMM_0, &msg , packet1.time_unix_usec , packet1.time_utc_ms , packet1.lat , packet1.lon , packet1.alt , packet1.year , packet1.hdop , packet1.speed , packet1.course , packet1.month , packet1.day , packet1.fix_quality , packet1.satellites , packet1.flags );
    mavlink_msg_gnss_fix_decode(&msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);

        memset(&packet2, 0, sizeof(packet2));
        mavlink_msg_to_send_buffer(buffer, &msg);
        for (i=0; i<mavlink_msg_get_send_buffer_length(&msg); i++) {
            comm_send_ch(MAVLINK_COMM_0, buffer[i]);
        }
    mavlink_msg_gnss_fix_decode(last_msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);
        
        memset(&packet2, 0, sizeof(packet2));
    mavlink_msg_gnss_fix_send(MAVLINK_COMM_1 , packet1.time_unix_usec , packet1.time_utc_ms , packet1.lat , packet1.lon , packet1.alt , packet1.year , packet1.hdop , packet1.speed , packet1.course , packet1.month , packet1.day , packet1.fix_quality , packet1.satellites , packet1.flags );
    mavlink_msg_gnss_fix_decode(last_msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);

#ifdef MAVLINK_HAVE_GET_MESSAGE_INFO
    MAVLINK_ASSERT(mavlink_get_message_info_by_name("GNSS_FIX") != NULL);
    MAVLINK_ASSERT(mavlink_get_message_info_by_id(MAVLINK_MSG_ID_GNSS_FIX) != NULL);
#endif
}

static void mavlink_test_can_loopback_status(uint8_t system_id, uint8_t component_id, mavlink_message_t *last_msg)
{
#ifdef MAVLINK_STATUS_FLAG_OUT_MAVLINK1
    mavlink_status_t *status = mavlink_get_channel_status(MAVLINK_COMM_0);
        if ((status->flags & MAVLINK_STATUS_FLAG_OUT_MAVLINK1) && MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS >= 256) {
            return;
        }
#endif
    mavlink_message_t msg;
        uint8_t buffer[MAVLINK_MAX_PACKET_LEN];
        uint16_t i;
    mavlink_can_loopback_status_t packet_in = {
        963497464,963497672,963497880,963498088,963498296,963498504,963498712,963498920,963499128,19107,247,58,125,192,3
    };
    mavlink_can_loopback_status_t packet1, packet2;
        memset(&packet1, 0, sizeof(packet1));
        packet1.time_boot_ms = packet_in.time_boot_ms;
        packet1.pass_count = packet_in.pass_count;
        packet1.fail_count = packet_in.fail_count;
        packet1.tx_frames = packet_in.tx_frames;
        packet1.rx_frames = packet_in.rx_frames;
        packet1.foreign_frames = packet_in.foreign_frames;
        packet1.bitrate = packet_in.bitrate;
        packet1.tx_id = packet_in.tx_id;
        packet1.last_rx_id = packet_in.last_rx_id;
        packet1.latency_ms = packet_in.latency_ms;
        packet1.result = packet_in.result;
        packet1.bus_state = packet_in.bus_state;
        packet1.tx_error_count = packet_in.tx_error_count;
        packet1.rx_error_count = packet_in.rx_error_count;
        packet1.flags = packet_in.flags;
        
        
#ifdef MAVLINK_STATUS_FLAG_OUT_MAVLINK1
        if (status->flags & MAVLINK_STATUS_FLAG_OUT_MAVLINK1) {
           // cope with extensions
           memset(MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS_MIN_LEN + (char *)&packet1, 0, sizeof(packet1)-MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS_MIN_LEN);
        }
#endif
        memset(&packet2, 0, sizeof(packet2));
    mavlink_msg_can_loopback_status_encode(system_id, component_id, &msg, &packet1);
    mavlink_msg_can_loopback_status_decode(&msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);

        memset(&packet2, 0, sizeof(packet2));
    mavlink_msg_can_loopback_status_pack(system_id, component_id, &msg , packet1.time_boot_ms , packet1.pass_count , packet1.fail_count , packet1.tx_frames , packet1.rx_frames , packet1.foreign_frames , packet1.bitrate , packet1.tx_id , packet1.last_rx_id , packet1.latency_ms , packet1.result , packet1.bus_state , packet1.tx_error_count , packet1.rx_error_count , packet1.flags );
    mavlink_msg_can_loopback_status_decode(&msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);

        memset(&packet2, 0, sizeof(packet2));
    mavlink_msg_can_loopback_status_pack_chan(system_id, component_id, MAVLINK_COMM_0, &msg , packet1.time_boot_ms , packet1.pass_count , packet1.fail_count , packet1.tx_frames , packet1.rx_frames , packet1.foreign_frames , packet1.bitrate , packet1.tx_id , packet1.last_rx_id , packet1.latency_ms , packet1.result , packet1.bus_state , packet1.tx_error_count , packet1.rx_error_count , packet1.flags );
    mavlink_msg_can_loopback_status_decode(&msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);

        memset(&packet2, 0, sizeof(packet2));
        mavlink_msg_to_send_buffer(buffer, &msg);
        for (i=0; i<mavlink_msg_get_send_buffer_length(&msg); i++) {
            comm_send_ch(MAVLINK_COMM_0, buffer[i]);
        }
    mavlink_msg_can_loopback_status_decode(last_msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);
        
        memset(&packet2, 0, sizeof(packet2));
    mavlink_msg_can_loopback_status_send(MAVLINK_COMM_1 , packet1.time_boot_ms , packet1.pass_count , packet1.fail_count , packet1.tx_frames , packet1.rx_frames , packet1.foreign_frames , packet1.bitrate , packet1.tx_id , packet1.last_rx_id , packet1.latency_ms , packet1.result , packet1.bus_state , packet1.tx_error_count , packet1.rx_error_count , packet1.flags );
    mavlink_msg_can_loopback_status_decode(last_msg, &packet2);
        MAVLINK_ASSERT(memcmp(&packet1, &packet2, sizeof(packet1)) == 0);

#ifdef MAVLINK_HAVE_GET_MESSAGE_INFO
    MAVLINK_ASSERT(mavlink_get_message_info_by_name("CAN_LOOPBACK_STATUS") != NULL);
    MAVLINK_ASSERT(mavlink_get_message_info_by_id(MAVLINK_MSG_ID_CAN_LOOPBACK_STATUS) != NULL);
#endif
}

static void mavlink_test_bringup(uint8_t system_id, uint8_t component_id, mavlink_message_t *last_msg)
{
    mavlink_test_bringup_status(system_id, component_id, last_msg);
    mavlink_test_serial_loopback_status(system_id, component_id, last_msg);
    mavlink_test_io_status(system_id, component_id, last_msg);
    mavlink_test_output_set(system_id, component_id, last_msg);
    mavlink_test_imu_data(system_id, component_id, last_msg);
    mavlink_test_gnss_fix(system_id, component_id, last_msg);
    mavlink_test_can_loopback_status(system_id, component_id, last_msg);
}

#ifdef __cplusplus
}
#endif // __cplusplus
#endif // BRINGUP_TESTSUITE_H
