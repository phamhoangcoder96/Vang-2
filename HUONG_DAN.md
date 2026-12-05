# Vang Việt Reverb – Hướng dẫn cài cho FL Studio

## Cách 1 (dễ nhất, không cần cài gì): build bằng GitHub
1. Đăng ký tài khoản GitHub (miễn phí) → New repository → đặt tên `VangVietReverb`.
2. Upload TOÀN BỘ nội dung thư mục này (kể cả thư mục `.github`, `Source`, `CMakeLists.txt`).
3. Vào tab **Actions** → chọn "Build VST3 Windows" → chờ ~10 phút (dấu tích xanh).
4. Kéo xuống mục **Artifacts** → tải `VangVietReverb-VST3.zip` → giải nén ra thư mục `Vang Viet Reverb.vst3`.

## Cài vào FL Studio
1. Chép thư mục `Vang Viet Reverb.vst3` vào:
   `C:\Program Files\Common Files\VST3`
2. Mở FL Studio → **Options → Manage plugins** → bấm **Find installed plugins** (Start scan).
3. Trong danh sách plugin, tìm **Vang Viet Reverb**, nhấp sao để thêm vào mục yêu thích.
4. Gắn vào Mixer: nhấp ô trống trong Mixer insert → chọn **Vang Viet Reverb**.

## Cách 2: tự build trên máy
Cần Visual Studio 2022 (workload "Desktop development with C++") và CMake:
    cmake -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release
File nằm trong `build\VangVietReverb_artefacts\Release\VST3\`.
