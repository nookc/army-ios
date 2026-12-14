# J2ME 250 – app iOS chạy game Java (.jar)

App iOS (SwiftUI, iOS 15+) có bộ máy J2ME viết bằng C++ (`Core/`), chạy file `.jar` J2ME trên iPhone. Dựng trên phoneME iOS (GPL-3.0, Duy Pham: https://github.com/phd051199/phoneME-iOS).

## Dùng

1. Mở app → bấm **+** → chọn file `.jar` (hoặc mở file `.jar` từ app Tệp bằng "Mở bằng…").
2. Thêm xong là vào game luôn, không cần cài đặt.
   - Jar Army (Army2.5.0 / Mobi Army): tự dùng màn dọc + bàn phím 4×2 (F1 ▲ LỰC MAX F2 / ◀ ▼ ▶ OK).
   - Jar khác: bàn phím J2ME thường. Giữ / chạm vào game trong thư viện → Cài đặt để chỉnh.
3. Lần sau mở app: bấm vào game trong thư viện để chơi tiếp.

## Thanh tab trên cùng

- **＋**: thêm tab — nhập file `.jar` mới, mở game trong thư viện (game vừa nhập nằm trên cùng), hoặc mở lại tab đang treo ngầm. Game đang mở thì chạm để **mở thêm bản mới**: dữ liệu lưu riêng, đăng nhập được tài khoản khác, chạy song song.
- **⚙ Cài đặt** (biểu tượng thanh trượt): tùy chỉnh bàn phím ảo — Di chuyển phím (kéo từng phím tới chỗ muốn, bấm Xong), Đổi kích thước nhóm phím, Nút hiển thị (ẩn bớt phím), Chọn bố cục, Hiện / ẩn bàn phím ảo, Đặt lại bàn phím. Vị trí lưu riêng cho từng game.
- **x1**: tốc độ game x1 / x2 / x3 / x5 (đồng hồ, sleep, timer của game chạy nhanh gấp N; áp dụng cho mọi tab). Giới hạn khung hình cũng tăng theo tốc độ, nên game chạy theo khung hình cũng nhanh lên. Game nặng có thể không đạt hết tốc độ vì giới hạn máy.
- Chạm tab để chuyển. Tab đang mở có nút **✕**: **Ẩn tab (vẫn treo)** — game vẫn chạy, giữ kết nối, mở lại bằng ＋ (mục "Đang treo ngầm"); hoặc **Thoát game**.
- **⏺**: ghi thao tác / auto click (chỉ chạy cho tab đang mở; đổi tab thì tự dừng):
  - **Ghi thao tác** → chơi bình thường → bấm nút đỏ để dừng & lưu. Bản ghi lưu theo từng game, phát lại 1 lần / 5 / 10 / 50 lần / lặp mãi.
  - **Auto click** → chọn nhịp (0,1 – 10 giây) → chạm vào chỗ cần bấm (hoặc bấm 1 phím) → app bấm lặp lại chỗ đó. Bấm nút cam để dừng.
- **🌙 Treo màn đen**: màn hình đen, độ sáng thấp nhất (tiết kiệm pin), máy không tự khóa; game, auto click, phát lại vẫn chạy. Chạm 2 lần để mở lại.
- **⊞**: về thư viện (game vẫn chạy).

> Khóa máy (nút nguồn) hoặc ra màn hình chính khi đang auto click / phát lại: game vẫn chạy và vẫn nhận auto click / phát lại. Chỉ **vuốt tắt app** trong đa nhiệm mới dừng hẳn mọi thứ.

## Bàn phím ảo gọn

- Bàn phím mặc định phủ kín phần dưới màn game: hàng trên **L | abc | R**, dưới là 8 hướng + F; **ẩn phím số**.
- **abc**: ẩn phím ảo, mở bàn phím iPhone để gõ chữ / số thẳng vào game (gõ số = phím số). Chạm vào màn game (hoặc bấm Xong) là bàn phím iPhone đóng, phím ảo hiện lại.
- Đổi lại bàn phím đủ số: menu trong game → Bàn phím → Chọn bố cục.

## Game có sẵn (tải về là chơi)

- Thư viện có mục **Game có sẵn**: bấm **Tải** → app tự tải `.jar`, tự nhập và vào game. Đã tải thì nút thành **Chơi**.
- Danh sách lấy từ file JSON trên mạng. Mặc định: `catalog/games.json` trong nhánh `chay-jar-tu-them` (sửa file là app thấy, không cần build lại). Muốn đặt trên web riêng: Cài đặt → **Game có sẵn** → dán link file JSON.
- Mẫu file:

```json
{
  "title": "Game có sẵn",
  "games": [
    {
      "id": "avatar250",
      "name": "Avatar 250",
      "vendor": "TeaMobi",
      "version": "1",
      "description": "Avatar 250 · Ngôi Nhà Hạnh Phúc",
      "jar": "https://avatar250new.com/Avatar250.jar",
      "icon": "https://.../icon.png"
    }
  ]
}
```

- `id` cố định, không đổi (app dùng để nhớ game đã tải). `icon`, `description`, `vendor` không bắt buộc.
- Có jar mới: thay file jar trên server rồi **tăng `version`** (vd "1" → "2") → người chơi thấy nút **Cập nhật**, bấm là tải bản mới, giữ nguyên dữ liệu / đăng nhập.

## Treo game (chạy ngầm khi tắt màn hình)

- **Chạy nền** bật sẵn: khóa màn hình hoặc mở app khác, game vẫn chạy và giữ kết nối.
- Cách mặc định: **âm thanh im lặng** – không cần cấp quyền, không tắt nhạc của app khác.
  Có thể đổi sang **Vị trí** (cần quyền "Luôn luôn") trong Cài đặt → Chạy nền.
- **Giữ màn hình luôn sáng**: không cho iPhone tự tắt màn hình khi đang chơi.
- Bật / tắt nhanh ở menu **⋯** của thư viện và menu **⋯** trong game (vuốt từ mép trên màn hình game xuống để hiện thanh công cụ).

## Build ra file cài

GitHub Actions (`.github/workflows/build-ipa.yml`) chạy trên máy macOS của GitHub, mỗi lần push lên nhánh `chay-jar-tu-them` hoặc bấm **Run workflow**:
- `J2ME250.ipa`: IPA chưa ký, ký bằng eSign, Scarlet, AltStore hoặc Sideloadly;
- `J2ME250-TrollStore.tipa`: cài bằng TrollStore (có JIT, mượt hơn).

Kết quả ở Release `ios-chay-jar-moi-nhat` và nhánh `ban-build-chay-jar`.

Giấy phép: GPL-3.0 (file `LICENSE`).
