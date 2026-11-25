#pragma once
// Bản rút gọn cho MCU nhỏ: giảm tài nguyên tĩnh, bỏ log Debug khi biên dịch.
#define EP_CFG_MAX_MODULES 4
#define EP_CFG_APP_QUEUE_DEPTH 8
#define EP_CFG_MAX_PARAMS 16
#define EP_CFG_MAX_COMMANDS 8
#define EP_CFG_LOG_LEVEL 2
#define EP_CFG_STACK_POOL_BYTES (10u * 1024u)
#define EP_CFG_MAX_THREADS 6
