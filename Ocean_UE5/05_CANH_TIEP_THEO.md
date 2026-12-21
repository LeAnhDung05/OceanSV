# Phiếu việc sau khi cụm tre đã đạt

Mỗi lượt chọn một mục. Astra truy nguồn và ghi mốc, Neon tạo tài sản, Astra nối lại, Neon duyệt ảnh cùng góc. Chỉ dùng các hệ thống đã xác nhận trong dự án.

## 1 • Vệt lạ trên biển và bầu trời

V16_BeachSurf có nét đen dọc trên mặt nước. V17_BeachSurf có dải ngang phía dưới đường chân trời và mây lấm tấm. Hai tệp xuất ở 1920 × 1080 và 1280 × 720. Chụp lại cùng phiên bản thử nếu bản cũ không còn. Không gọi đây là lỗi do nâng phiên bản.

- Astra cố định thời tiết, pha sóng và camera khi có thể. Chụp lúc mới đặt camera, sau khi ổn định và lúc lia. Tắt từng nhóm rồi bật lại trước khi thử nhóm tiếp. Ưu tiên hạt mưa, vệt hiệu ứng, lớp phản xạ và mặt nước chồng. Nếu vệt dọc biến mất cùng hạt, xem kích thước, vòng đời, vận tốc và vùng cắt của hạt.
- Nếu vệt ngang giữ khoảng cách với camera, xem ranh lưới gần/xa, mức chi tiết, độ lệch sóng ở mép, tọa độ UV, mức mip và mặt phẳng nước trùng. Nếu cố định trong thế giới, khoanh mesh và vùng giao nhau. Nếu chỉ xuất hiện khi di chuyển, thử AA ở cùng độ phân giải nội bộ và kiểm tra dữ liệu vận tốc. Tách mây ra khỏi phản xạ bằng thử riêng lớp mây. Nếu dùng mây vật liệu phẳng, kiểm tra vân lặp và lọc texture trước khi chỉnh thông số mây thể tích.
- Neon giữ dải xanh ngọc nông của V16_SunnyBeach, làm bọt có mảng vỡ, lỗ rỗng và vệt rút theo bãi. Giảm đều đặn ở rìa bọt. Nếu cá góc phải là hình tạm có thể tới gần, sửa đường bao vây và chuyển động đuôi. Duyệt đoạn sóng lên, vỡ, rút, không còn đường cắt ở ba độ cao máy.

## 2 • Bờ cát, cây ven biển và toàn đảo

V17_CoastalFlora cho thấy các nhánh thẳng giao nhau rõ trên cát. Neon làm chạc có cổ nhánh, tiết diện thu nhỏ và cong lệch về phía sáng. Nếu là rễ chống, cho rễ chạm cát ở độ sâu khác nhau. Phân biệt rễ và thân. Astra loại các cụm cây chồng vị trí, giữ hành lang đi bộ. Dùng V17_CoastalWild duyệt chân đá và mặt sau lá.

V16_DawnShore và V16_DawnOcean có vệt sáng ấm nên giữ. Neo độ ướt theo tầm sóng thực tế. Chia cát khô, cát ẩm vừa rút nước và màng nước mỏng. Dùng chuyển tiếp không đều, giảm phản xạ ở cát cao. Biến thiên độ dày mây và khoảng trời hở, không phủ cam lên toàn bộ vùng râm. Kiểm tra cùng bờ lúc trưa và bình minh. V16_IslesOverview có ba dáng đảo rõ. Ưu tiên phá lặp tán theo độ dốc và độ ẩm, giữ dáng đảo từ xa, kiểm tra cả khi tiếp cận bằng bè.

## 3 • Thác Mây và suối

V16_ThacMay, V16_SpearFalls, PCG_V16_Riverside. Neon chia dòng theo gờ đá miệng thác, cho vài luồng tách và hợp ở độ cao khác nhau. Giữ khe tối xuyên qua, làm mép mờ không đều. Tại chân, tránh màn chữ nhật, thêm vùng bọt dày tại điểm va, tia bắn thấp và sương mỏng tan theo khoảng cách. Chỉ đặt vệt ẩm ở đường nước chạm đá. Astra nối hướng chảy từ hồ xuống bậc dưới, cho bọt lệch quanh đá và loãng dần ở dòng êm. Đo chi phí lớp trong suốt. Duyệt từ xa, lệch bên và sát mặt nước để lộ giao tuyến.

## 4 • Bàn tay, rìu, giáo và dao phay

V16_AxeBamboo, V16_SpearFalls, V17_DaoPhay_Inspect. Neon sửa tư thế nắm theo đường kính từng cán, ngón cái tì đối diện, các đốt cong khác nhau. Thêm nếp gấp ở khớp, lòng tay và viền móng. Giảm đồng đều ở da, kiểm tra hiện tượng tay sáng tối khác môi trường. Tách dây bện, thớ gỗ, đá mẻ và vết mài ở cạnh dao. Kiểm tra pháp tuyến cạnh vát, roughness và môi trường phản chiếu trước khi nâng sáng mặt dao đen. Xác nhận vật liệu dao theo thiết kế. Astra kiểm tra socket, xoay cổ tay, cầm thường, xem vật phẩm, vung, va chạm, thu về. Không suy ra dao che tầm nhìn khi chơi từ riêng tư thế Inspect.

V17_Bag_DaoPhay hiện cả “Đã có trong túi” và “ENTER Rèn dao phay”. Xác minh luật tạo bản thứ hai. Nếu được phép, thử “Rèn thêm 1 dao” kèm chi phí. Nếu chỉ sở hữu một, chỉ hiện thao tác hợp lệ. Công thức gỗ, đá, lá cọ cần mô tả hợp lý nếu dao trông như thép. Ghi đề xuất riêng, giữ nguyên kinh tế và save trong đợt sửa đồ họa.
