# Neon 4 · Tối ưu vật liệu và model của bản Fab

Làm trên OceanSV, dự án OceanSurvival.uproject dùng Unreal 5.9. Mục tiêu là giảm thời gian GPU tại rừng tre và suối mà vẫn giữ chất lượng Điện ảnh 100%. Máy thử có GTX 1660 SUPER 6 GB, i3-12100F và 16 GB RAM.

## Việc của Neon 4

1. Đọc Docs/ThuVienFab.md và Docs/CanhQuanFab.md. Dùng model thật theo Source/OceanSurvival/Visuals/{FabGrove,FabAccents,ArchipelagoGrove}.h. N1 là mẫu cũ, cần xác minh xem vật liệu và model nào thật sự được dùng trước khi tối ưu.
2. Kiểm tra vật liệu lá, cỏ và nền đất. Tìm phần tính lặp, vùng lá trong suốt chồng nhau, xử lý gió và số lần lấy mẫu không cần thiết. Đối chiếu shader ở Source/OceanSurvivalEditor/Shading/V16 với chỗ nối trong OceanPhotorealisticAssets.cpp. Phân biệt các material Fab có sẵn với shader tự tạo trong dự án.
3. Làm một thay đổi có thể bật tắt cho từng vấn đề có bằng chứng. Ưu tiên dùng lại phép tính hoặc mẫu trùng, giữ nguyên màu, normal, alpha, chuyển động, độ dày tán và độ nét ở gần. Với model tĩnh quá nặng, có thể viết script UE Python tạo bản sao thử có LOD phù hợp ở xa. Không ghi đè model hoặc texture gốc.
4. Bàn giao patch, mã kiểm tra và báo cáo trong Work/VisualPilot/Neon4/PerfFab/. Ghi tên model, đường dẫn, điểm cần tích hợp, cách hoàn tác, rủi ro, số đo thực tế nếu có. Ghi rõ phần chưa đo. Đặt báo cáo tại N2.md. Chỉ ghi trong thư mục này để tránh xung đột.

## Phối hợp

Astra phụ trách OceanWorld.cpp, cấu hình kết xuất, bóng đổ, Lumen, đo FPS và tích hợp. Trong khi Astra đang đo, không chạy thêm UE, build, cook hay chỉnh trực tiếp Source, Config hoặc Content. Có thể phân tích ngoại tuyến, tạo patch và chạy kiểm tra độc lập trong PerfFab. Không thay đổi gameplay, mật độ cây, độ phân giải hay chất lượng tổng thể.

Dùng Docs/Preview/QuanDao cho hình gốc và Saved/IslandStills/views.txt cho các góc RungTre, BoSuoi, ThamCo, DeoMay, ToanCanh, MomDa. Astra đo cả trước và sau với cùng vị trí và ánh sáng. Không suy diễn FPS từ số tam giác hoặc số phép toán shader.
