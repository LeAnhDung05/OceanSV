# Lượt 2 • Neon 4 • Sản xuất tài sản cận cảnh

Bạn phụ trách tạo hình cho Ocean Survival. Đọc A0.md. Dùng Refs/PCG_V16_BambooRoots.png, V16_BambooRoots.png, PCG_V16_Riverside.png, V17_CoastalWild.png và V16_AxeBamboo.png. Giữ đường nắng cong bên trái, tán tre xanh ô liu, vùng râm mát, đất có độ ẩm. Khi nhìn nghiêng ở 0,5 m phải nhận ra vật liệu và chỗ vật thể chạm đất.

## Chọn cách thực hiện theo nguồn đã xác nhận

- Có nguồn Blender/DCC hoặc mô hình quét được phép dùng → sửa hình thật, kiểm tra tỉ lệ, trục, pivot, UV, normals, xuất bằng quy trình sẵn có. Giữ tệp gốc và ghi giấy phép, nguồn. Không tự tải hoặc mua gói tài sản.
- Nguồn tạo hình bằng code → chỉ viết mô-đun đã được A0 giao hoặc gửi patch riêng theo chữ ký hàm thật. Dùng seed ổn định, tạo đỉnh và UV theo chiều dài cung. Không sinh lại hình học mỗi khung hình. Nếu code luôn ghi đè khi vào game, báo Astra nối lại nguồn thay thế.
- Chỉ có UE Editor → thử biến thể trên bản sao tài sản, dùng công cụ tạo hình đã có. Chỉ có chat → xuất đặc tả, script DCC phù hợp phiên bản đã xác nhận hoặc patch văn bản cùng cách chạy. Ghi CHƯA DỰNG nếu chưa có sản phẩm. Tuyệt đối không tạo .uasset dạng văn bản hoặc đổi tên ảnh thành vật liệu.

## Mẫu cần giao

1. Lá rộng. Tạo ít nhất ba dáng thực sự khác nhau cho một loài gồm lá non cuộn, lá trưởng thành võng, lá già rách nhẹ. Dựng đường gân giữa theo đường cong. Đặt các vòng cắt dày hơn ở chỗ cong, tạo hai cánh lệch nhẹ và chóp võng. Thử 8–12 đoạn dọc, 3–5 đỉnh ngang cho phiến gần, bổ sung khi còn gấp khúc. Đây là điểm bắt đầu. Cuống đi liền vào thân. Kiểm tra khi tắt texture, khi nhìn ngang và khi có nền trời phía sau.
2. Thân tre. Làm một bụi gồm thân non, trưởng thành, già. Đốt lồi có mép bất đối xứng, độ thuôn và chiều dài lóng thay đổi dọc thân. Giảm sọc đều, thêm lớp phấn ngắt quãng và sẹo bẹ riêng từng đốt. Dùng một gốc nở nhẹ ăn vào dốc, bẹ khô và vài rễ con lộ ở phần đất xói. Tránh bộ chân đen tỏa đều và thân hở đáy. Xuất điểm bám đất để Astra đặt lên dốc.
3. Cỏ. Tạo bụi thấp dày gốc, bụi trưởng thành xòe, cụm gãy và lá khô. Lưỡi cỏ cong mềm, bản hẹp dần, lệch hướng và có biến thiên chiều cao. Cố định gốc trong mask gió. Nộp bán kính thật từng cụm để dùng khi loại vùng đá.
4. Đất và đá. Chuẩn bị đất nén ở lối đi, đất mùn có lá rụng ở rìa, đất ẩm trong chỗ trũng. Tách hoa văn lớn, chi tiết hạt nhỏ và vài lá khô nổi thật. Không in sẵn bóng đổ hoặc sỏi lặp trong Base Color. Tạo đá có mặt gãy lớn, cạnh mòn, chân vùi, rêu theo vùng giữ ẩm hoặc khe. Bản đồ vùng ẩm điều khiển cả độ nhám lẫn màu với mức khác nhau. Giữ mặt đá trống để kiểm tra cỏ mọc xuyên.

## Vật liệu và xuất bản

- Chụp dưới đèn trung tính và ánh sáng thật của cảnh. Xem riêng Base Color trước khi giảm xanh. Kiểm tra UV bằng lưới ô vuông. Kiểm tra kênh, quy ước normal và cấu hình nhập. Texture màu thông thường dùng sRGB, dữ liệu mask tuyến tính tắt sRGB. Đọc quy ước đóng kênh của dự án trước khi nối AO, Roughness, Metallic. Không tự đoán thứ tự.
- Với hệ vật liệu truyền thống tương thích, thử Two Sided Foliage cho lá mỏng. Đưa mask độ dày đã ánh xạ đúng chiều vào phần điều khiển ánh sáng xuyên lá, giảm xuyên ở gân. Dùng Masked khi cần cắt viền, thu gọn phần trong suốt thừa. Kiểm tra mặt sau, tránh đảo normal hai lần. Lá không cần Emissive để sáng trong râm. Đá, lá và gỗ sạch phi kim để Metallic bằng 0. So sánh lúc có gió và đứng yên.
- Khi làm LOD giữ độ đầy tán, không để phiến bỗng thành tam giác trắng. Nếu dự án dùng Nanite, thử một cụm và đo chi phí vùng chồng lá trước khi nhân rộng. Nộp thumbnail hoặc góc xem thật, bảng kích cỡ, vật liệu, pivot, đường dẫn, phụ thuộc, trạng thái đã xuất/đã nhập/đã xem trong game ở N1.md. Không đổi bản đồ, HUD hay chỉnh hậu kỳ chung.
