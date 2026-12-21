# Hiệu năng cảnh đảo v1.3

## Phép đo

Dùng UnrealEditor-Cmd 5.9 trên macOS, Metal SM5, bộ nhớ hệ thống 16 GB. Ở mỗi bước, chạy lại hai lượt theo cùng thứ tự rừng tre, suối dưới thác, mép biển. Mỗi ô dưới đây là ba trung vị theo thứ tự đó, tính bằng mili giây. Số nhỏ hơn là tốt hơn.

Các cảnh dùng tọa độ và góc máy trong `Tests/PerfViews.txt`. Chế độ `-game -OceanStills` đọc danh sách từ `Saved/IslandStills/views.txt` trong bản Editor. Dòng kết thúc bằng `profile` chạy mô phỏng ở bước 1/30 giây, bỏ 12 khung đầu và ghi 40 mẫu gồm 19 khung đứng yên và 21 khung tiến 5,2 cm mỗi bước. Cảnh được vẽ ngoài màn hình ở 1280 × 720, tỷ lệ 100%, không truyền tải texture theo nhu cầu, không âm thanh. Giữ nguyên độ nét 0,42, SSR 3 và ô sương 8 pixel. Không ghi PNG trong lúc đo.

Dòng `OceanProfile` ghi tên điểm, số khung, thời gian CPU cập nhật cảnh, phần CPU xử lý biển và thời gian khung do UE báo. Chi phí biển bao gồm cập nhật lưới và gửi dữ liệu cho UE, không bao gồm thời gian GPU thực thi. Số khung chỉ phản ánh tuyến thử ngắn. Các lần tải đầu, di chuyển qua nhiều vùng và bản Windows cần đo riêng.

| Bước | CPU cập nhật biển (ms) | Thời gian khung (ms) | Kết luận |
|---|---|---|---|
| v1.2 với bộ đo | 19,48 / 20,44 / 18,08 | 33,62 / 46,05 / 19,76 | Mốc so sánh |
| Giữ lưới, lấy lại mẫu đáy biển khi đổi ô | 7,39 / 7,88 / 6,83 | 34,10 / 47,09 / 18,07 | Giảm CPU. Khung hình ở rừng và suối vẫn phụ thuộc chi phí dựng cảnh. |
| Tính các dải sóng song song | 3,71 / 3,84 / 3,13 | 33,75 / 47,13 / 17,44 | Giảm tiếp CPU. Mỗi tác vụ ghi các hàng riêng rồi mới cập nhật lưới. |
| Chia vùng cây từ 28 m còn 14 m, đổi khoảng hiển thị chi tiết | 2,97 / 3,18 / 2,90 | 28,85 / 31,53 / 16,40 | Giảm số tam giác dựng ở xa và thời gian khung tại suối. |
| v1.3 với đầy đủ đồ họa và giao diện | 3,50 / 3,62 / 3,17 | 30,95 / 32,77 / 16,93 | Bản dùng để xuất ảnh. |

## Kiểm tra hồi quy

- Cảnh tre, suối và bờ biển đều có ngưỡng 6 triệu tam giác cho cụm cảnh quan trước khi loại bỏ đối tượng ngoài tầm nhìn. Kiểm riêng 25 ô cây và lá rụng gần chân người chơi, với ngưỡng 1,1 triệu tam giác.
- Kiểm thử `OceanSurvival.Geometry.Buffers` đối chiếu lưới tái sử dụng với lưới mới khi đứng yên, dịch chuyển qua ô và đổi thời gian. Đối chiếu độ cao và độ sâu giữa lưới với mô phỏng.
- Kiểm tra 8.192 mẫu sóng, tiếp xúc tay và cán, chuyển động theo bước chân cùng cấu trúc cây và đá bằng bộ kiểm thử trong `Tests`.

## Kiểm tra lại trên v1.3.1

Cùng máy Mac, UE 5.9 Metal SM5 ở 1280 × 720, hai lượt liên tiếp theo `Tests/PerfViews.txt`. Số liệu bên dưới đến từ lần chạy lại cả hai bản. Mỗi cảnh có 80 mẫu của UE, bao gồm các khung hình chậm ngay sau khi tải. Cột p95 lấy mẫu thứ 76 khi sắp xếp tăng dần. Cột cuối chỉ dùng 40 mẫu ở lượt thứ hai.

| Cảnh | Phiên bản | Trung vị (ms) | p95 (ms) | Trung vị lượt hai (ms) |
|---|---|---:|---:|---:|
| Rừng tre | 1.3 | 33,75 | 400,00 | 32,39 |
| Rừng tre | 1.3.1 | 29,71 | 400,00 | 29,11 |
| Ven suối | 1.3 | 35,16 | 41,18 | 34,38 |
| Ven suối | 1.3.1 | 33,27 | 36,88 | 32,85 |
| Bờ biển | 1.3 | 17,74 | 20,24 | 17,88 |
| Bờ biển | 1.3.1 | 16,54 | 18,06 | 16,51 |

Cảnh rừng đầu tiên vẫn giật khi tải. UE ghi nhiều mẫu 400 ms, trong khi khoảng cách thời gian giữa một số dòng nhật ký còn dài hơn. Con số này không phản ánh đầy đủ thời gian chờ. Hai lần chạy có thể khác nhau về tình trạng bộ nhớ và bộ đệm. Chưa đo Windows.

`Tests/ReviewViews.txt` lưu góc máy, thời gian, vật cầm và trạng thái giao diện của 16 ảnh Full HD trong `Docs/Preview/v131`. Các góc máy này dùng để kiểm tra hình ảnh riêng với tuyến đo 720p.
