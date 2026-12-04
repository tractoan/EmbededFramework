#pragma once
// Giao diện web nhúng trong firmware (comm::WebServerStream phục vụ). Nội dung: web_assets.cpp, SINH bởi
// tools/web/build_web.py từ web/index.html – sửa trang ở web/index.html rồi chạy lại công cụ.
#include <cstddef>

#include "comm/web_stream.hpp"

namespace bringup_web {
extern const comm::WebAsset kAssets[];
extern const std::size_t kAssetCount;
}  // namespace bringup_web
