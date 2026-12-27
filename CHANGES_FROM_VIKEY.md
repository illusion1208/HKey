# Thay đổi so với Vikey

HKey được sửa đổi từ Vikey commit `7ec60e6ad52815d58bd76e60f0f992612285ff01` (`7ec60e6`) bởi `illusion1208`,
từ 2026-11-01 đến nay. Giấy phép: GPL-3.0 (giữ nguyên như bản gốc).

## Thêm
- Gõ tắt (`macro.txt`), xem [DECISIONS.md](DECISIONS.md) (H1)
- Bản portable; cập nhật qua GitHub Releases (`illusion1208/HKey`)
- Chế độ trễ phím cho Terminal/Electron; tự viết hoa (`AutoCap.h`)
- Auto-correct (`TouchModel`) trên Windows, hoàn tác bằng Backspace
- Bỏ dấu xoay vòng (`RotationalTone`) và danh sách ứng dụng loại trừ (Game Mode / Blacklist)
- Bản cập nhật ký Ed25519 (H7), gõ tắt có dấu câu (H11), bỏ qua ô mật khẩu (H12)
- Lấy từ Vikey sau bản gốc (D53, D73): teencode (mặc định tắt, H10), loại trừ app điều khiển từ xa (H12)

## Sửa
- `Uint64` dùng `uint64_t` (trước đây `unsigned long` chỉ 32-bit trên Windows)
- Đồng bộ `KeyStates` khi Backspace xóa ký tự có dấu; `resetTypingSession()` dọn đầy đủ trạng thái gõ
- Sửa lỗi focus menu bar trên Chrome khi bấm phím tắt `Alt+Z`
- Liên kết tĩnh MSVC runtime (`/MT`) và build MinGW tĩnh (`-static`)
- Dùng một nguồn version duy nhất từ file `/VERSION`

## Bỏ
- Mã nguồn macOS, iOS, Android, Linux, website và cấu hình `project.yml`
- File tài nguyên/release kế thừa không dùng của Vikey (`Vikey.*`, `Tools/release/*`)
- Onboarding tự mở ở lần chạy đầu; autostart qua Task Scheduler; nút gửi góp ý `vikey.app`
- Appcast `vikey.app` (thay bằng GitHub Releases)
