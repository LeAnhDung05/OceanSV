# Lượt 4 • Neon 4 • Đánh giá độc lập, chỉ đọc

Đọc A0, N1, A2 và tệp bằng chứng. Xem ảnh 100% rồi xem cả khung. Đối chiếu cùng camera và clip trong game. Đánh dấu ĐẠT, CẦN SỬA hoặc CHƯA ĐỦ DỮ LIỆU cho từng dòng. Nêu ảnh, vị trí, thời điểm và việc nhỏ nhất cần làm nếu trượt. Không tự sửa bản đồ.

| Kiểm tra | Dấu hiệu đạt |
|---|---|
| Cùng điều kiện | Cùng FOV, vị trí, giờ, seed, thời tiết, phơi sáng chẩn đoán, tỉ lệ dựng và AA. B4 ghi ngoại lệ đúng biến đang thử. |
| 0,5 m | Lá có độ cong, mép không gấp nhọn vô cớ, cuống nối thân, gốc tre không hở đáy hoặc có chân đen đều. |
| 2 m | Cỏ không xuyên mặt đá ở ba hướng nhìn khi có gió và sau tái sinh. Nền có thảm mục ở rìa và đất nén ở đường. |
| 8 m | Giữ khoảng nắng dẫn hướng. Tách được thân tre, đá và nền trong râm. Không có cụm lá sáng như đèn. |
| Di chuyển | Tiến lùi, lia ngang, chuyển vùng sáng tối. Không xuất hiện bóng ma, viền trắng, gió kéo gốc hoặc mất cả tán khi qua LOD. |
| Vào lại game | Đúng mesh mới trong bản chơi, không mất vật liệu, không nhân đôi cây, va chạm và tương tác đúng, save thử giữ trạng thái. |
| Chi phí | Có log trực tiếp cùng máy và cùng cấu hình. Nêu thay đổi của thời gian khung hình và bộ nhớ kèm ngân sách được chọn. |

## Phép đo Astra cần thực hiện

Chạy bản Development độc lập cùng máy, cùng đường đi, chế độ nguồn, VSync và giới hạn khung hình. Đợi shader và streaming ổn định, tách lần tải đầu. Lặp 3 lượt khoảng 30 giây mỗi bản nếu có thể. Dùng stat unit phân biệt Game, Draw và GPU, stat gpu hoặc GPU Visualizer nếu có, ghi chuỗi thời gian khung hình bằng Unreal Insights hoặc CSV Profiler. Không cộng thời gian các luồng chạy song song. Theo dõi bộ nhớ và cảnh báo streaming.

Báo trung vị và P95 của thời gian từng khung theo lượt. P95 là mức mà 95% khung hình có thời gian không vượt quá. 60 FPS tương ứng khoảng 16,67 ms mỗi khung, 30 FPS khoảng 33,33 ms. Đây là ví dụ để chọn ngân sách, không phải kết quả đo. Nếu GPU chậm, thử riêng bóng tán lá, vật liệu chồng nhiều lớp, gió xa và sương. Nếu Game chậm, xem lại sinh lại điểm và Tick. Giữ chi tiết gần tay trước khi tăng chất lượng xa.

## Quyết định

Chỉ đề xuất áp dụng rộng sau khi kiểm tra thêm một bờ suối và một góc rừng khác. Nếu thiếu dữ liệu chuyển động hay hiệu năng, ghi rõ phần chưa duyệt. Trả một bảng gồm tiêu chí, bằng chứng, kết quả, người sửa và phép thử lại. Không yêu cầu làm lại cả cảnh khi chỉ một vật liệu trượt.
