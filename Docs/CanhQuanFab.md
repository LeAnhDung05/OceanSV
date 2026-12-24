# Cảnh quan quần đảo

[Mở bộ ảnh và kéo để so sánh](Preview/QuanDao/SoSanh.html) · [Danh mục Fab và đường dẫn trong UE](ThuVienFab.md) · [Số liệu bản cũ](CanhQuanFabV1.md)

Mở [ChoiThu.bat](../ChoiThu.bat) trong OceanSV. Dự án chính là [OceanSurvival.uproject](../OceanSurvival.uproject). Bản dựng cảnh riêng OceanSV_DoHoa vẫn giữ nguyên.

| Khu vực | Chi tiết để quan sát |
|---|---|
| Đảo Bình Minh | Từ bãi xuất phát đi về phía nam khoảng 23 m để xem tre, dương xỉ và cây non dưới tán rừng. Theo suối lên Thác Mây để xem đá xếp tầng và rễ nổi. |
| Đảo San Hô | Cát sáng, hoa hồng biển, cỏ các đụn cát và sỏi thành vệt theo bờ nước. |
| Đảo Mỏm Đá | Cụm thông, bách xù, vách đá và các khối đá trụ. |
| Đèo phía nam | Rừng lá rộng thay đổi theo cao độ, với cây dương, phong và bạch quả. |

## Model và vật liệu

Trong 30 mục đã lưu trên Fab, 28 gói có nội dung dùng được trong dự án UE. Hai mục Granite Rock chỉ có bản tham chiếu UEFN. Danh mục tra cứu có 91 model riêng biệt, gồm các bản dự phòng. Khi có Nanite, hai mẫu Bracken Fern và Common Bulrush thay cho bản tĩnh tương ứng. Bốn texture của FreshCan bổ sung chi tiết cát, đá, nền rừng và cỏ vào địa hình sẵn có. Dự án chỉ dùng một số model cỏ và sỏi của MW Landscape. Bản đồ, vị trí tài nguyên và dữ liệu lưu vẫn dựa trên địa hình của game.

Lần cập nhật này thêm 917 tệp tài nguyên, khoảng 6,44 GiB, vào Content. Nhóm Megaplants có 14 mẫu cây và bụi sử dụng trực tiếp cấu trúc Nanite. Với Aleppo Pine, Hornbeam, Silver Birch, Black Alder và Beach Rose, game dùng các phần cành hoặc hoa trong gói để tạo tầng cây thấp. Cây lớn trên sườn dốc dùng các mẫu spruce và European Beech. Dừa có thể chặt, một số cây nhiệt đới và các đồ vật tương tác vẫn giữ model cũ.

## Kiểm tra trong game

Nhấn **F3** để xem hiệu năng. **F7** chuyển lần lượt từ Điện ảnh sang Hiệu năng, Cân bằng rồi về Điện ảnh. Game khởi động ở mức Điện ảnh, độ phân giải nội bộ 100%. Máy dùng DirectX 12 và Shader Model 6 có thể hiển thị các cụm lá Nanite. Lần mở đầu trên máy mới có thể mất nhiều phút để UE tạo bộ nhớ đệm shader và mesh. Nếu cần kiểm tra riêng các lưới tĩnh, thêm `-OceanStaticGrove` vào lệnh chạy game. Tham số `-OceanOriginalGrove` khôi phục lớp cây đá cũ cho phiên chạy đó.

Các góc quay thử dùng `-OceanStills` trên bản Development trong UE Editor, không nạp hoặc ghi vào ô lưu của người chơi.

## Kết quả trên máy thử

- 37/37 kiểm tra phần lõi đạt, gồm sinh tồn, tải bản lưu và di chuyển từ bãi xuất phát đến thác. 5/5 kiểm tra tự động Unreal đạt, một bài có cảnh báo do truy vấn kiểm tra kết nối mạng hết thời gian chờ.
- Game ghi nhận 89 model riêng biệt được đặt trong thế giới khi chạy qua 13 góc máy. Con số này bao gồm cả những cụm ở ngoài khung hình. [Bộ ảnh](Preview/QuanDao/SoSanh.html) có 6 cặp cùng góc máy và 6 góc mới.
- Máy thử dùng i3-12100F, GTX 1660 SUPER, RAM 16 GB, DirectX 12 và SM6. Lệnh thử chạy game qua UE với `-RenderOffscreen -corelimit=4`, ở 1280 × 720, mức Điện ảnh. Mỗi mẫu lấy 40 khung hình sau 12 khung khởi động tại vị trí đo.

| Khu vực | FPS trung bình |
|---|---:|
| Rừng tre | 23,1 |
| Bờ suối | 22,7 |

Đây là hai phép đo ngắn. [ChoiThu.bat](../ChoiThu.bat) mặc định mở cửa sổ 1440 × 810, nên FPS thực tế có thể khác. Lần chạy này chưa kiểm tra bản đóng gói Windows độc lập.

## Giới hạn còn lại

Trong lượt chuyển qua 13 góc máy, Unreal báo một lần hàng đợi cập nhật bóng ảo (VSM) bị đầy đối với các model không dùng Nanite. Thử loại chúng khỏi lớp bóng ở xa cho kết quả 23,9 FPS ở rừng tre và 22,5 FPS ở bờ suối. Cảnh báo vẫn xuất hiện. Dự án giữ cấu hình bóng đầy đủ và các ảnh trong bộ so sánh được chụp với cấu hình này.

Một số vách đá vẫn có cạnh khá vuông khi nhìn toàn đảo và mây phía chân trời còn ít chi tiết. Các bản lưu thật của người chơi không được dùng cho đợt kiểm thử này.
