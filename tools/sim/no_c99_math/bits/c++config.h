// Giả lập libstdc++ được BUILD KHÔNG có hàm toán học C99 (toolchain nhúng có thư viện C thiếu lround, round...):
// đặt thư mục này trước include hệ thống (-I) -> <cmath> không khai báo std::lround, std::round, std::isfinite...
// Dùng bởi job `no-c99-math` của tools/ci/verify.sh để chắc code không phụ thuộc phần đó của <cmath>.
#include_next <bits/c++config.h>
#undef _GLIBCXX_USE_C99_MATH_TR1
#undef _GLIBCXX_USE_C99_MATH
#undef _GLIBCXX11_USE_C99_MATH
#undef _GLIBCXX98_USE_C99_MATH
