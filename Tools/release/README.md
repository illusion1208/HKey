# Ký bản cập nhật (H7)

HKey chỉ tự cài một bản cập nhật khi `update.txt` của release có chữ ký Ed25519 hợp lệ
(`update.txt.sig`) của khoá công khai được build vào app (`Windows/App/update_pubkey.txt`).
Chưa có file khoá công khai thì updater vẫn chạy như cũ: chỉ so SHA-256.

`update.txt` liệt kê mọi file `.exe` mà updater có thể tải, kèm SHA-256 và kích thước:

```
hkey-update 1
version 1.3.0
file HKey-1.3.0-x64-Setup.exe <sha256> <số byte>
file HKey-1.3.0-x64.exe <sha256> <số byte>
...
```

Updater từ chối bản phát hành khi: thiếu `update.txt` hoặc `update.txt.sig`, chữ ký sai,
`version` khác tag của release hoặc không mới hơn bản đang chạy, file tải về không có trong
`update.txt`, hoặc SHA-256 và kích thước trên GitHub khác với `update.txt`.

## Một lần: tạo khoá

Build `hkey_sign` (cùng lúc với các tool khác: `cmake -S Windows -B Windows/build` rồi
`cmake --build Windows/build --target hkey_sign`; file nằm ở `Windows/build/tools/`), rồi chạy
trên máy của bạn, **ngoài repo**:

```
hkey_sign keygen %USERPROFILE%\.hkey\update_signing_key.txt Windows\App\update_pubkey.txt
```

- `update_signing_key.txt` là khoá bí mật (64 ký tự hex). Giữ riêng, sao lưu ở nơi an toàn,
  không commit, không gửi qua chat. Mất khoá thì các bản đã cài không còn nhận cập nhật tự động.
- Commit `Windows/App/update_pubkey.txt`. Từ bản build đầu tiên có file này, HKey yêu cầu chữ ký.
- `Windows/App/update_pubkey.txt` hỗ trợ nhiều khoá (mỗi dòng một khoá công khai 64 hex, bỏ qua dòng trống và dòng bắt đầu bằng `#`), để có thể nhúng sẵn khoá dự phòng cất offline nhằm xoay vòng khoá về sau.
- Muốn CI tự ký: thêm secret `HKEY_UPDATE_SIGNING_KEY` (nội dung file khoá bí mật) vào
  environment `release` của repo.

## Mỗi lần phát hành

Job `package` luôn tạo `update.txt`. Có secret thì job ký luôn và kiểm lại với
`update_pubkey.txt`. Không có secret thì ký tay trước khi publish bản nháp:

```
gh release download v1.3.0 -p update.txt
hkey_sign sign %USERPROFILE%\.hkey\update_signing_key.txt update.txt
hkey_sign verify Windows\App\update_pubkey.txt update.txt
gh release upload v1.3.0 update.txt.sig
```

Bản 1.3.0 vẫn kèm asset `HKey.exe` cũ để máy đang chạy 1.2.x (chưa biết kiểm chữ ký) cập nhật được.
