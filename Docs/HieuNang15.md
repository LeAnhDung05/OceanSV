# Đảo Bình Minh và hiệu năng v1.5

## Khu vực mới

Đếm các ô 1 × 1 m có tâm cao hơn mực biển trung bình 22 cm trên cùng một lưới. Diện tích đất tăng từ 64.778 lên 98.990 m², tương đương 52,8%. Có 98.976 m² nối liền với bãi xuất phát trên lưới này. Diện tích khô thực tế ở bờ thay đổi theo sóng. Quần đảo vẫn có ba đảo.

[Kiểm tra bán đảo](../Tests/HighlandTests.h) dùng bản lưu thử do mã v1.4 tạo. Bè ở vị trí cũ nay nằm trên đồi. Khi đọc tệp, trò chơi dời bè và người lái ra vùng nước gần đó. Túi đồ, số lần chặt và thời gian mọc lại vẫn được giữ. Lần ghi tiếp theo dùng OSV2. Tệp này không tương thích ngược với v1.4.

Thử nghiệm đi bộ dùng bộ điều khiển chuyển động của game, tốc độ cập nhật 60 Hz. Nhân vật đi theo đường qua đèo từ X = −320 đến −468 m trong 42 giây, không nhảy hay chạy nước rút. Đoạn này nằm trong bán đảo phía nam.

## So sánh cùng tuyến

Chạy UE 5.9 trên Mac M1 Pro 16 GB, Metal SM5, 1280 × 720, tỷ lệ kết xuất 100%. Mỗi bản chạy hai phiên A và B. Mỗi phiên dùng 480 khung hình, gồm sáu cảnh, mỗi cảnh hai lượt, mỗi lượt lấy 40 khung sau 12 khung làm nóng. Các số dưới đây tính bằng mili giây, nhỏ hơn là tốt hơn. P95 là ngưỡng mà 95% khung hình có thời gian bằng hoặc thấp hơn.

| Cảnh | Trung vị v1.4 A / B | Trung vị v1.5 A / B | P95 v1.4 A / B | P95 v1.5 A / B |
|---|---:|---:|---:|---:|
| Mép sóng | 15,73 / 15,73 | 14,32 / 14,26 | 17,12 / 16,43 | 15,28 / 15,08 |
| Qua ranh giới ô bờ cát | 15,64 / 15,73 | 14,46 / 14,25 | 16,48 / 16,72 | 15,47 / 14,98 |
| Rừng tre | 22,33 / 22,41 | 22,27 / 22,16 | 25,88 / 24,40 | 23,89 / 22,84 |
| Qua ranh giới ô rừng | 21,95 / 22,09 | 21,99 / 21,92 | 23,02 / 22,76 | 23,32 / 22,61 |
| Ven suối | 23,19 / 23,33 | 23,46 / 23,50 | 24,24 / 25,71 | 24,40 / 24,17 |
| Qua ranh giới ô ven suối | 23,20 / 23,27 | 23,43 / 23,46 | 25,34 / 23,97 | 24,71 / 24,17 |

Ở mép sóng, thời gian khung trung vị giảm khoảng 9%. Lưới biển giảm từ 27.225 xuống 16.641 đỉnh, đồng thời giảm khoảng cách mẫu gần người chơi từ 19 xuống 16 cm. CPU tính và gửi lưới biển ở mép sóng mất 1,30–1,44 ms so với 2,04–2,41 ms trước đây. Bọt nước dùng mặt nạ tạo trước theo bốn kênh và có các mức lọc theo khoảng cách.

Vùng suối chậm thêm khoảng 0,2 ms mỗi khung. Bộ nhớ thường trú cực đại của tiến trình UE theo `/usr/bin/time -l` là 1,90–1,99 GB ở v1.5 so với 1,48–1,76 GB ở v1.4. Đây là số đo toàn tiến trình. Tải nền, bộ nhớ đệm và trình điều khiển đồ họa có thể ảnh hưởng kết quả. Chưa đo bản Windows, chơi kéo dài hoặc hiệu năng ở độ phân giải chụp ảnh.

## Tuyến kiểm tra bổ sung

Một phiên v1.5 độc lập, 80 khung mỗi cảnh, cùng cấu hình 720p.

| Cảnh | Trung vị | P95 |
|---|---:|---:|
| Đầu đèo | 19,34 | 20,26 |
| Rừng phía nam | 17,43 | 18,12 |
| Vách đá | 14,80 | 15,37 |
| Đường xuống biển | 13,98 | 14,87 |
| Mưa lớn ở mép sóng | 13,95 | 14,99 |
| Vịnh san hô | 14,41 | 15,23 |

## Kiểm tra lại số liệu

Dùng cấu hình chụp và đo như [v1.4](HieuNang14.md). Dữ liệu trong `Docs/Perf15` gồm giá trị bộ nhớ cực đại và các dòng OceanProfile từ nhật ký. Từ thư mục dự án, chạy hai lệnh sau để kiểm tra đủ số khung và in lại số đo.

```sh
python3 Tests/report-performance.py Docs/Perf15/v14-a.txt Docs/Perf15/v14-b.txt Docs/Perf15/v15-a.txt Docs/Perf15/v15-b.txt
python3 Tests/report-performance.py --views Tests/PerfPeninsula15.txt Docs/Perf15/peninsula.txt
```

[Ảnh gốc UE5](Preview/v15) được chụp riêng ở 1920 × 1080. Danh sách góc máy lần lượt là [16 cảnh đối chiếu](../Tests/ReviewViews.txt), [6 cảnh ngoài trời](../Tests/ScenicViews14.txt) và [12 cảnh bán đảo](../Tests/PeninsulaViews15.txt). Giao diện trong chế độ chụp dùng túi đồ thử nghiệm.
