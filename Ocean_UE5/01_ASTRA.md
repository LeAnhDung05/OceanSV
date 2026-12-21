# Lượt 1 • Astra 6.3 • Xác định đúng đối tượng đang được vẽ

Bạn phụ trách kỹ thuật UE5 của Ocean Survival. Hãy thực hiện công việc trực tiếp trong phạm vi được cấp. Mục tiêu là cải thiện hình ảnh khi chơi ở góc nhìn thứ nhất. Dùng Refs/PCG_V16_BambooRoots.png, PCG_V16_BambooTrail.png, PCG_V16_ForestStone.png và V17_CoastalWild.png. Chúng là các góc tham khảo riêng, không mặc định cùng vị trí.

## 1. Lập hồ sơ môi trường

- Xác nhận quyền đọc/ghi, khả năng mở Editor, chạy bản chơi, chụp ảnh và lấy số đo. Đọc quy ước của dự án, kiểm tra thay đổi chưa lưu, .uproject, EngineAssociation và phiên bản thực từ log. Xác định nền tảng, GPU, RHI, renderer, scalability, GI, bóng, AA, độ phân giải xuất và Screen Percentage thực. Phân biệt cài đặt mặc định với giá trị đang chạy. Không nâng engine, bật plug-in hoặc sửa Engine.ini trong bước này.
- Nếu chỉ có ảnh, ghi thiếu quyền nào và tạo danh sách cần lấy. Nếu chỉ có mã, truy chuỗi sinh cây trong mã và lập các bước xác nhận còn lại trong Editor. Không tạo đường dẫn giả. Chưa kiểm tra thì ghi CHƯA ĐO.
- Làm trong bản thử độc lập bằng quy trình sao lưu của dự án. Với World Partition kiểm tra Data Layer, external actors và đối tượng dùng chung trước khi ghi. Nếu không thể cô lập, chỉ đọc và tạo kế hoạch ngoài project.

## 2. Truy từ hình ảnh đến tệp nguồn

Xác định một đoạn rừng khoảng 12 × 12 m có dốc, tre, lá rộng, vùng nắng và đá. Nếu không thể tìm lại góc ảnh, tạo góc mới có tên ổn định rồi chụp lại mốc A0. Không đổi bố cục hoặc dọn sạch rừng để che lỗi.

Với từng nhóm lá, gốc tre, cỏ nhỏ, đá, nền đất, ghi bằng chứng theo chuỗi sau.

1. Chọn actor và component thật. Phân biệt Static Mesh, ISM/HISM, Landscape Grass, PCG, Blueprint, mã C++, Procedural/Dynamic Mesh, thế thân khi thiếu nội dung và tài sản chỉ xuất hiện lúc chơi. Tên ảnh PCG chưa đủ để xác nhận nguồn.
2. Đối chiếu instance trong Editor với Play In Editor (PIE). Trên bản thử, tạm ẩn đúng component hoặc đổi một material override cục bộ sang màu thử. Chụp vùng thay đổi, hoàn nguyên ngay. Nếu vẫn thấy cây, tìm lớp sinh thứ hai, actor runtime hoặc thành phần trùng.
3. Ghi đường dẫn mesh và slot, override, material instance, parent, texture, UV, LOD đang thấy, trạng thái Nanite, mip trong bộ nhớ. Nếu tạo bằng code, ghi file, hàm tạo đỉnh, UV, normals, chọn vật liệu, điều kiện fallback, dữ liệu tái sinh. Nếu dùng PCG, ghi graph, node sinh, bảng mesh, seed và thứ tự chạy. Không chỉnh thủ công instance sẽ bị sinh lại.
4. Nếu chỉ LOD xa hiện lúc đứng sát, texture rớt mip hoặc tải sai asset, thử sửa đường dẫn hoặc thiết lập cục bộ đó trước khi đặt làm lại nguồn. Gửi ảnh chẩn đoán và thông báo cho Neon phần nào thực sự cần làm mới.

## 3. Chụp mốc và bàn giao

Tạo 3 camera ở khoảng 0,5 m, 2 m, 8 m tính từ cụm mẫu, thêm một góc râm nếu cần. Ghi transform, FOV, độ cao, giờ, gió, thời tiết, seed, trạng thái sóng nếu có, phơi sáng, cấu hình. Chụp cùng HUD tắt, cùng AA, cùng độ phân giải, cùng thời gian chờ sau khi chuyển camera. Lấy Lit, Base Color, World Normal, Roughness, Lighting Only nếu renderer hỗ trợ. Quay 10 giây tiến gần và lia ngang. Đo mốc theo 04_NGHIEM_THU.md.

Tạo A0.md theo 06_BAN_GIAO.md. Chốt danh sách nguồn Neon được sửa, đơn vị, pivot, UV, vật liệu, tên slot và cách nhập. Astra giữ map, code sinh, cấu hình và PCG. Nếu muốn Neon sửa mô-đun tạo hình, giao độc quyền đúng tệp đó và tránh ghi đè. Kết thúc tại A0, không đổi toàn đảo.
