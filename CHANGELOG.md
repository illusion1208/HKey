# Changelog

Định dạng theo [Keep a Changelog](https://keepachangelog.com/vi/1.1.0/).
Mỗi bản phát hành **phải** có mục ở đây; CI lấy nội dung mục này làm release notes.

## [Unreleased]

## [1.3.0] - 2026-12-27
### Thêm
- Tự sửa lỗi gõ tự học từ bị người dùng từ chối: hoàn tác bằng Backspace hoặc xoá gõ lại từ gốc (trong 30 giây) 2 lần (vd: `agy` → `gay`) thì HKey tự ghi nhớ và không sửa từ đó nữa.
- Gõ tắt có dấu câu và ký hiệu: `v.v`, `ko?`, `tp.hcm`, `5/5`, `a-b`, `c++`.
- Bỏ qua ô mật khẩu (mặc định bật): trong ô mật khẩu, Telex, gõ tắt và tự sửa lỗi không chạy.
- Cốc Cốc được nhớ ngôn ngữ theo trang web như Chrome.
- Danh sách loại trừ mặc định có thêm các app điều khiển máy từ xa (Remote Desktop, TeamViewer, AnyDesk, RustDesk, Parsec, VNC Viewer, Citrix, VMware Horizon, Moonlight); danh sách đã lưu được thêm một lần.
- Tuỳ chọn chính tả teencode (theo Vikey D53), mặc định tắt.
- Bản cập nhật có chữ ký Ed25519 (`update.txt`, `update.txt.sig`) với khóa công khai nhúng sẵn (chính + dự phòng), công cụ ký `hkey_sign`; CI tự ký khi phát hành qua environment `release`.
- `hkey_keytiming.exe` để đo khoảng cách giữa Backspace và chữ mới của chế độ trễ phím.
### Sửa
- Chế độ trễ phím không còn chặn toàn bộ bàn phím và chuột 15–25 ms mỗi lần thay chữ; Backspace và chữ mới giờ thực sự cách nhau.
- Gõ tắt khớp theo chữ đang hiện trên màn hình: `uow` là "ươ", phím dấu được tính (`kix` là "kĩ").
- `k: không` trong `macro.txt` không còn chèn dấu cách thừa trước "không".
- Bản portable cập nhật qua UAC không còn mở lại HKey với quyền admin.
- Mất chữ cái đứng trước khi gõ `w` (hoặc `[`) ra `ư`/`ơ` rồi xoá: `tw`, Backspace, `rust` từng ra `rust` thay vì `trust` (lỗi của H8).
- Không tự viết hoa trong terminal, trình soạn code và ô mật khẩu (`git` sau Enter không còn thành `Git`; mật khẩu sau trang nhập email không bị viết hoa chữ đầu).
- Backspace sau khi tự sửa lỗi gõ bằng Enter không còn gõ lại từ cũ vào ô chat trống.
- Bảng emoji đã đóng không còn có thể giữ toàn bộ phím của hệ thống.
- Bật/tắt gõ tắt từ khay hệ thống không còn chạm vào bộ đệm của luồng bàn phím (data race).
- Cập nhật bản portable thất bại thì mở lại HKey cũ thay vì để máy không có bộ gõ.
### Thay đổi
- Nhật ký gõ được đọc trên luồng nền, cửa sổ Settings không bị đơ khi file lớn.
- Tự cài lại hook bàn phím/chuột khi Windows âm thầm gỡ hook (gõ tiếng Việt "tự nhiên mất").
- Đọc ô địa chỉ trình duyệt từ bộ nhớ đệm thay vì quét toàn bộ cây UI Automation mỗi giây; không đổi site khi đang gõ trong ô địa chỉ.
- Updater không theo chuyển hướng từ HTTPS xuống HTTP.
- `unit_test` chạy đủ các kiểm tra ở bản Release (trước đây `assert` bị `NDEBUG` bỏ qua).
- Thu gọn cửa sổ Cài đặt thành 2 tab Cơ bản và Nâng cao.
- Chuyển kho mã nguồn và địa chỉ kiểm tra cập nhật sang `illusion1208/HKey`.

## [1.2.3] - 2026-12-03
### Sửa
- Mất chữ tiếng Việt sau khi Backspace; đồng bộ lại `KeyStates` khi xóa ký tự có dấu.
- Reset đầy đủ trạng thái gõ (`resetTypingSession()`) khi đổi ứng dụng, trang web hoặc ngôn ngữ.
- Reset `tempDisableKey` khi Backspace trong chế độ tắt kiểm tra chính tả.

## [1.2.2] - 2026-11-27
### Thêm
- Tự sửa lỗi gõ (`TouchModel`), hoàn tác bằng Backspace và nút bật/tắt trong Settings.

## [1.2.1] - 2026-11-26
### Thay đổi
- Gia cố và tối ưu engine/app.
### Sửa
- Lỗi focus menu bar trên Chrome khi bấm `Alt+Z`.
- `Uint64` dùng `uint64_t` thay cho `unsigned long` (tránh sai kích thước 32-bit trên Windows).

## [1.0.28] - 2026-11-17
### Sửa
- Cấu hình CMake cho static MSVC runtime (`/MT`) đặt đúng sau `project()`.

## [1.0.27] - 2026-11-17
### Thay đổi
- Liên kết tĩnh MSVC runtime: file exe chạy trực tiếp không cần cài VC++ Redistributable.

## [1.0.26] - 2026-11-17
### Thêm
- Updater cho bản portable (kiểm tra SHA-256); CI tự động đóng gói phát hành.
- Chế độ trễ phím cho Terminal/Electron; tự viết hoa đầu câu (`AutoCap`).
### Thay đổi
- Bỏ autostart qua Task Scheduler (bị Windows Defender gắn cờ).
- Không hiện onboarding ở lần chạy đầu.

## [1.0.25] - 2026-11-01
### Thêm
- Phiên bản đầu tiên: đổi tên sang HKey, gõ tắt (`macro.txt`), tự cập nhật từ GitHub Releases.
### Thay đổi
- Giao diện gọn hơn (bỏ nút góp ý).
