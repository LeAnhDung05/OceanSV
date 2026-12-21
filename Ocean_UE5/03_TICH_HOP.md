# Lượt 3 • Astra 6.3 • Tích hợp và chứng minh thay đổi

Đọc A0.md, N1.md và 04_NGHIEM_THU.md. Kiểm tra nguồn thực sự tồn tại, đúng phiên bản, có quyền sử dụng, đúng tỉ lệ, pivot và slot. Nếu chỉ có đặc tả, ghi rõ phần cần sản xuất. Tiếp tục các sửa chữa độc lập có thể kiểm tra. Không coi ảnh ý tưởng là kết quả trong UE.

## Tách bốn lần thử trên cùng góc máy

- B1 thay hình học. Giữ vật liệu cũ nếu UV tương thích. Nếu không, so sánh hai hình dưới cùng vật liệu xám trung tính. Chụp góc nghiêng chân tre và lá. Ghi lại mesh thực đang dùng khi chơi. Kiểm tra va chạm, chặt, nhặt và tải lại.
- B2 thay vật liệu. Đưa vào texture mới, kiểm tra màu, normal, độ nhám và xuyên sáng. Xem cùng ánh sáng, không đổi LUT hay exposure. Nếu hình chỉ rõ sau khi ép một mip hoặc LOD thì điều tra screen size, streaming, giới hạn chất lượng và nhóm texture. Không đặt Never Stream toàn bộ.
- B3 chỉnh bố trí. Tạo hoặc cập nhật vùng loại trừ đá, lối đi, nước. Áp dụng cho đúng nguồn sinh đã thấy ở A0. Kiểm tra mục dưới. Chụp trước và sau khi tạo lại vùng.
- B4 kiểm tra ánh sáng. Chỉ thay phần có bằng chứng. Đo lại và trả chế độ phơi sáng gameplay trước khi quay clip cuối. Ghi rõ nếu bắt buộc đổi nhiều biến một lúc.

## Cỏ không xuyên đá và rễ không lơ lửng

1. Tạo đá trước, lấy vị trí, xoay, kích thước thực sau biến đổi. Dùng hình chiếu vùng đá chạm đất hoặc thể tích va chạm sát hình. Dùng hộp bao làm bước lọc nhanh, kiểm tra chính xác ở mép để tránh vòng đất trống đều. Phân biệt đá trên cầu hoặc vách cao với đá ở cùng cao độ mặt đất.
2. Chọn điểm ứng viên trên đúng bề mặt đất. Áp dụng độ lệch, xoay và tỉ lệ cuối trước phép thử. Với điểm sát đá, loại nếu khoảng cách có dấu đến biên chân đá nhỏ hơn bán kính bụi đã nhân tỉ lệ cộng biên độ nghiêng cần thiết. Kiểm tra lưỡi cỏ khi bật gió. Cho phép ngoại lệ rêu bám khe có nhãn riêng.
3. Nếu dùng PCG, có thể dùng Surface Sampler, Projection, Difference hoặc Distance và lọc thuộc tính theo dạng dữ liệu phiên bản hiện tại. Thiết lập bounds của điểm theo kích thước thật. Self Pruning giữa các bụi không tự loại đá thuộc nguồn khác. Xem debug điểm trước và sau lọc rồi mới Static Mesh Spawner. Nếu dùng C++/Blueprint, kiểm tra vùng lân cận theo ô khi sinh. Nếu Landscape Grass, sửa mask lớp cỏ theo đường sinh thực tế.
4. Thử tre trên đất phẳng và dốc. Lấy mẫu cao độ ở tâm và xung quanh chân, giữ thân gần hướng mọc tự nhiên. Vùi nhẹ phần đáy, bỏ vị trí nếu gốc mất tiếp xúc hoặc chìm cả đốt. Giữ dải thưa dọc lối, cụm dày ở rìa. Không đặt lại ngẫu nhiên cây đã bị người chơi chặt hay đổi ID liên kết save.
5. Tạo lại hai lần cùng seed, sau đó thử một seed khác trên bản thử riêng. Kiểm tra sau khi rời và quay lại vùng streaming, khởi động PIE và mở lại bản đồ. Tìm lớp sinh lặp. Ghi số điểm đầu vào, số bị loại, số được sinh, và ảnh vùng chân đá. Không chạy quét toàn đảo trong Tick.

## Rừng tối và lá sáng gắt

So sánh Base Color, Lighting Only và Lit, thử thay một lá bằng vật liệu trung tính. Nếu màu lá gắt ngay trong Base Color, kiểm tra texture, sRGB, tham số màu và màu theo instance. Nếu chỉ mặt sau sáng, kiểm tra normal, Two Sided, Subsurface Color và Emissive. Nếu nền tối ngay trong Lighting Only, kiểm tra tán che chồng, Sky Light, nguồn sáng gián tiếp và cách cập nhật giờ trời. Nếu chỉ Lit cuối bị bệt, kiểm tra exposure, local exposure, đường cong màu và LUT bằng cách tắt thử từng yếu tố.

Nếu Lumen thực sự chạy, dùng Lumen Overview, Lumen Scene và Surface Cache để đối chiếu đá, vách và vật che. Kiểm tra biểu diễn khoảng cách khi dùng software tracing. Không kết luận từ một màu debug trên lá. Nếu dùng giải pháp khác, kiểm tra ánh sáng bầu trời, dữ liệu bake hoặc giải pháp GI tương ứng. Không bật ray tracing chỉ cho ảnh sau. Giữ màu trời và độ đọc của lối đi ở cả rừng lẫn bờ.

Xuất A2.md kèm ảnh, clip, thông số và đường hoàn tác cho từng nhóm. Mỗi thay đổi phải chỉ ra vì sao người chơi thấy khác, tệp đã sửa và phép thử thật.
