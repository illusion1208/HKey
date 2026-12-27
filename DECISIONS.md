# Nhật ký quyết định của HKey

Quyết định riêng của HKey, mới nhất ở trên. Mã `H-xx` dùng để gắn tag cho test case,
giống mã `D-xx` của Vikey ([docs/upstream/VIKEY_DECISIONS.md](docs/upstream/VIKEY_DECISIONS.md)).

Trạng thái: **Shipped**, **Agreed**, **Rejected**.

## H12. Bỏ qua ô mật khẩu; app điều khiển từ xa; Cốc Cốc; nhật ký gõ đọc nền
**Trạng thái:** Agreed (đã có mã, chờ phát hành)
**Quyết định:**
- `PasswordFieldBypass = 1` (mặc định bật, công tắc "Bỏ qua ô mật khẩu"): khi UI Automation xác nhận ô đang gõ là ô mật khẩu, phím đi thẳng tới ứng dụng (không Telex, không gõ tắt, không tự sửa); trạng thái gõ được đặt lại khi vào và khi ra. Chỉ ô đã **xác nhận** mới tính (khác AutoCap, vốn coi ô chưa rõ là ô mật khẩu), để một câu trả lời UIA chậm không tắt tiếng Việt ở chỗ khác; vài phím đầu trước khi UIA trả lời vẫn qua engine. Phím tắt đổi ngôn ngữ vẫn chạy. Nhật ký gõ không ghi phím trong ô mật khẩu.
- Danh sách loại trừ mặc định thêm các app điều khiển máy từ xa (theo D73 của Vikey): `mstsc`, `msrdc`, `msrdcw`, TeamViewer, AnyDesk, RustDesk, Parsec (`parsecd`), VNC Viewer, Citrix (`cdviewer`, `wfica32`), VMware Horizon (`vmware-view`, `vmware-remotemks`), Moonlight. Máy ở xa đã có bộ gõ riêng; gõ Telex ở cả hai đầu sẽ thành chữ đôi. Danh sách đã lưu được thêm các app này **một lần** (`BlacklistDefaultsVersion = 2`), không bỏ gì người dùng đã sửa; nút khôi phục mặc định dùng `prefs::defaultBlacklist()`.
- Cốc Cốc (`browser.exe`, cũng là tên tiến trình của Yandex Browser; cả hai đều dựa trên Chromium) vào danh sách trình duyệt: nhớ ngôn ngữ theo trang web và sửa lỗi gợi ý thanh địa chỉ như Chrome. Danh sách trình duyệt chỉ còn một chỗ (`site::browserExeNames()`).
- Nhật ký gõ: đọc 512 KB cuối file (300 sự kiện) trên luồng nền rồi gửi kết quả về cửa sổ, không làm đơ Settings.

## H11. Gõ tắt khớp theo chữ trên màn hình; phím tắt có dấu câu
**Trạng thái:** Agreed (đã có mã, chờ phát hành)
**Vấn đề:** (1) phím tắt chứa `. , / ' ; : ! ?` không bao giờ chạy vì các phím này kết thúc từ (`v.v`, `ko?`, `5/5`); phím tắt chứa `-`, `+` hay bắt đầu bằng số thì chỉ xoá phần sau dấu đó. (2) Ở chế độ tiếng Việt, HKey so khớp phím đã gõ và gộp phím đôi Telex: `uow` thành "uơ" chứ không phải "ươ", phím dấu bị bỏ qua, nên phím tắt viết bằng chữ có dấu (`kĩ`, `ươ`) không khớp. (3) `k: không` giữ cả dấu cách ở đầu chữ thay.
**Quyết định:**
- Ở chế độ tiếng Việt, so với từ engine đang hiện (`vKeyGetCurrentWordScreen`). Phím đã gõ chỉ dùng dự phòng khi engine giữ đúng số phím đã gõ (phím tắt viết bằng phím Telex như `ddc` vẫn chạy). Số ký tự xoá luôn là độ dài chữ trên màn hình. Engine không đọc được từ (quá dài) thì không thay.
- Dấu câu `. , / ' ; : ! ?`: nếu chữ trên màn hình cộng dấu đó vẫn là đầu của một phím tắt, dấu đó nối vào phím tắt và vẫn được gõ ra như thường; gặp dấu cách, Enter hay dấu câu không nối được thì mới thay. Nếu không có phím tắt khớp đủ, bỏ các dấu câu ở cuối, thay phần còn lại và gõ lại các dấu đó (có cả `tp` và `tp.hcm` thì `tp.` + dấu cách thành `thành phố. `). Không có phím tắt nào bắt đầu bằng `k.` thì `k.` vẫn thay ngay như cũ.
- Phím mà engine ngắt từ nhưng gõ tắt không coi là dấu kết thúc (`-`, `=`, `\`, `` ` ``, phím số có Shift, chữ số ở đầu từ) được ghi nhận cùng chữ engine đang hiện, nên `a-b`, `c++`, `5/5` chạy.
- Engine sửa lại từ ngay trước dấu câu đã nối: nếu là khôi phục chính tả thì lấy lại phím gốc, còn lại thì huỷ phím tắt đang gõ. Backspace lùi vào phần đã nối, tự sửa lỗi gõ, tự chuyển tiếng Anh cũng huỷ.
- Sau dấu cách, engine vẫn giữ từ trước để Backspace khôi phục; `vKeyGetCurrentWordScreen` coi từ hiện tại là rỗng (nếu không thì `v .v` thành "vvân vân").
- `macro.txt`: bỏ dấu cách và tab ở hai đầu chữ thay (`\t` viết thoát vẫn giữ).
**Test:** `Windows/Tests/macro_test.cpp` mục 16–18 (gõ qua engine thật theo đúng thứ tự gọi của hook).

## H10. Teencode (D53 của Vikey), mặc định tắt
**Trạng thái:** Agreed (đã có mã, chờ phát hành)
**Quyết định:** chép `Engine/TeencodeData.h` và luật chính tả teencode của Vikey D53 (`z`/`dz`, `ie`/`oy` mở, `k` sau `i`/`ư`, từ điển cuối từ). HKey để mặc định **tắt** (`Teencode = 0`, công tắc "Chính tả teencode") vì luật này nới kiểm tra chính tả: khi bật, `bies` thành "bíe" thay vì trả về phím gốc. Khác Vikey: HKey đã sửa cách đặt dấu cho "iê", nên với "ie" mở (không mũ, không phụ âm cuối) phải đặt dấu lên `i` khi bật teencode (`miej` thành "mịe", giống golden của Vikey).
**Test:** `rules.tsv` thêm 12 dòng D53 (cột đầu `1t` bật teencode cho dòng đó; 2 dòng kiểm tra lúc tắt); golden không đổi khi tắt.

## H9. Chế độ trễ phím không dùng Sleep trong hook
**Trạng thái:** Agreed (đã có mã, chờ phát hành); thay cách làm của H5
**Vấn đề:** H5 gọi `Sleep` giữa Backspace và chữ mới bên trong hook bàn phím. Phím `SendInput` gửi ra từ trong hook xếp hàng sau phím đang được hook, nên chúng chỉ đến ứng dụng sau khi hook trả về: Backspace và chữ vẫn đến sát nhau, còn toàn bộ bàn phím và chuột của hệ thống bị chặn 15–25 ms mỗi lần thay chữ.
**Quyết định:** hook gửi Backspace rồi trả về ngay; phần chữ còn lại do luồng hook gửi từ `SetTimer` (tối đa 25 ms, `timeBeginPeriod(1)` chỉ trong lúc chờ). Phím đến trước khi chữ được gửi: gửi chữ trước, phím đó bị nuốt và gửi lại ngay sau (giữ thứ tự). Nhấp chuột lúc đang giữ chữ: gửi chữ, rồi nhấp lại tại chỗ con trỏ. Lần thay chữ tiếp theo luôn gửi phần còn treo trước.
**Đo:** `hkey_keytiming.exe` (`Windows/Tests/keytiming.cpp`) in khoảng cách từ Backspace cuối đến chữ đầu tiên mà cửa sổ nhận được. **Chưa đo trên Windows thật**; cần đo trước khi phát hành.

## H8. Đồng bộ KeyStates khi Backspace và reset phiên gõ nhất quán
**Trạng thái:** Shipped 1.2.3
**Vấn đề:** khi ngắt từ bằng phím không phải ký tự hoặc đổi ngữ cảnh, `_typingStates` / `_spaceCount` không được dọn đồng bộ; bấm Backspace sau đó có thể kéo lại từ phiên trước gây lỗi chính tả và mất dấu dù đang ở chế độ `V`. Ngoài ra, bấm Backspace trong từ có dấu không gỡ phím tạo dấu tương ứng khỏi `KeyStates`, và khi tắt kiểm tra chính tả (`vCheckSpelling = 0`) thì `tempDisableKey` không được reset.
**Quyết định:**
- Thêm `resetTypingSession()` xóa sạch `_typingStates`, `_specialChar`, `_spaceCount = 0` và `vAutoSwitchForget()`, gọi tại các điểm chuyển ngữ cảnh/phiên trong `Core.cpp`.
- Đồng bộ `KeyStates` bằng `removeLastKeyState()` khi Backspace xóa ký tự có dấu/thanh (giữ `TONEW_MASK` nếu từ vẫn còn `ư`/`ơ`) và reset `tempDisableKey = false` khi `vCheckSpelling == 0`.
**Test:** `Tools/autoswitch/rules/rules.tsv` (mã `H8`) và `Windows/Tests/unit_test.cpp` (Test 10).

## H7. Updater kiểm chữ ký Ed25519
**Trạng thái:** Agreed (đã có mã, dự kiến 1.3.0)
**Vấn đề:** updater 1.0.26–1.2.x chỉ so SHA-256 với `SHA256SUMS.txt` nằm cùng release, nên không chống được trường hợp release bị thay.
**Quyết định:** manifest `update.txt` ký Ed25519, khóa giữ ngoài repo; updater nhúng public key, từ chối mọi bản không có chữ ký hợp lệ hoặc có version ≤ version hiện tại. Phiên bản 1.3.0 vẫn kèm asset cũ để máy đang chạy 1.2.x cập nhật được.
**Cách làm:**
- `update.txt` (UTF-8, LF): dòng `hkey-update 1`, `version X.Y.Z`, rồi `file <tên> <sha256> <kích thước>` cho từng file; `update.txt.sig` là chữ ký 128 ký tự hex trên đúng các byte đó. Mã chung ở `Windows/App/UpdateManifest.*` (TweetNaCl, `third_party/tweetnacl.c`).
- Public key nhúng lúc build: `-DHKEY_UPDATE_PUBKEY=<64 hex>` hoặc file `Windows/App/update_pubkey.txt`. Không có key thì updater chạy như cũ (chỉ SHA-256), CMake ghi rõ điều đó khi cấu hình; có key thì **bắt buộc** chữ ký, và version, tên file, SHA-256, kích thước trong manifest phải khớp release.
- Khóa bí mật (seed 32 byte, 64 hex) tạo bằng `hkey_sign keygen`, giữ ngoài repo; CI ký khi có secret `HKEY_UPDATE_SIGNING_KEY` và tự kiểm lại bằng `update_pubkey.txt`. Hướng dẫn: `Tools/release/README.md`.
- Bản portable cần quyền admin để ghi đè: tiến trình cập nhật chạy qua UAC, còn HKey mới được mở lại bằng một tiến trình **không** nâng quyền, chờ bản admin xong (tối đa 120 s).
**Test:** `update_manifest_test` (vector RFC 8032, sửa byte, parser); đã đối chiếu chéo với thư viện `cryptography` của Python.

## H6. Auto-correct (TouchModel) trên bàn phím vật lý
**Trạng thái:** Shipped 1.2.2
**Quyết định:** bật mặc định (`AutoCorrect = 1`, có công tắc tắt trong Settings) và hỗ trợ hoàn tác bằng Backspace ngay sau khi tự sửa (`UndoAutoFixWithBackspace` + `_autoCorrectUndoneRaw` chặn sửa lặp lại cùng một từ thô). Khi người dùng hoàn tác hoặc xoá sửa lại đúng từ gốc (trong vòng 30 giây) **2 lần**, HKey tự đưa từ đó vào danh sách bỏ qua lưu ở `AutoCorrectIgnore` / `AutoCorrectRejects` (`AutoCorrectLearn.h`) để không tự sửa từ đó nữa.
**Lưu ý:** TouchModel của Vikey được tinh chỉnh cho bàn phím cảm ứng iOS; ngưỡng false-fix trên desktop cần theo dõi và đo lại nếu mở rộng tập từ.

## H5. Chế độ trễ phím cho Terminal/Electron; tự viết hoa
**Trạng thái:** Shipped 1.0.26
**Quyết định:**
- Bật mặc định chế độ trễ phím (`TerminalDelayEnabled = 1`, mặc định `15 ms` qua `SendInput` + `timeBeginPeriod(1)`) cho nhóm ứng dụng Terminal/CLI và Electron/Chromium để tránh mất thứ tự Backspace và ký tự Unicode khi thay từ nhanh. Cách chờ bằng `Sleep` trong hook được thay ở H9.
- Bật mặc định tự viết hoa đầu câu (`AutoCapitalize = 1` qua `AutoCap.h`), tôn trọng số thập phân, URL, từ viết tắt và hủy nếu bấm Backspace hoàn tác.

## H4. Bỏ autostart bằng Task Scheduler (quyền admin)
**Trạng thái:** Shipped 1.0.26
**Lý do:** tạo Scheduled Task chạy với quyền cao bị Windows Defender gắn cờ nhầm. Autostart hiện dùng khóa registry người dùng `HKCU\Software\Microsoft\Windows\CurrentVersion\Run` (`HKey`), đồng thời tự dọn legacy task cũ nếu tồn tại.

## H3. Không hiện onboarding ở lần chạy đầu
**Trạng thái:** Shipped 1.0.26
**Lý do:** trên Windows, người dùng bản portable hoặc bộ cài kỳ vọng mở `HKey.exe` là gõ được ngay ở khay hệ thống thay vì bị chặn bởi hộp thoại hướng dẫn 4 bước; bảng hướng dẫn vẫn mở được từ Settings khi cần.

## H2. Cập nhật qua GitHub Releases, bản portable
**Trạng thái:** Shipped 1.0.25
**Quyết định:** bỏ appcast `vikey.app`; kiểm tra bản mới qua GitHub Releases (`illusion1208/HKey`); phát hành song song bộ cài Inno Setup (per-user, không cần admin) và bản portable chạy trực tiếp `HKey.exe`.

## H1. Gõ tắt (macro.txt)
**Trạng thái:** Shipped 1.0.25
**Bối cảnh:** Vikey đã bỏ gõ tắt (`VIKEY_DECISIONS` mục 10). Người dùng UniKey/EVKey cần tính năng này.
**Quyết định:**
- Đọc `k:không` và `k||không` (tương thích UniKey/EVKey) trong `macro.txt` cạnh `HKey.exe` hoặc `LocalAppData\HKey`.
- Khớp chữ hoa/thường: `k` -> `không`, `K` -> `Không`, `K` (Caps Lock) -> `KHÔNG`.
- Thay chữ bằng một lần `SendInput` (không nháy phím, không kẹt autocomplete).
- Tự nạp lại khi file được lưu (`ReadDirectoryChangesW` / timestamp check).
**Test:** `Windows/Tests/macro_test.cpp`.
