# Đảo Bình Minh · Kiểm tra địa hình trước khi rải cây

**Task 1 · Ocean Survival v1.5.0 · Unreal Engine 5.9**

Mở [L_BinhMinh_PCG_Test](../../Content/OceanDev/L_BinhMinh_PCG_Test.umap) trong Content Browser ở `/Game/OceanDev`. Bấm Play để xem toàn cảnh. Map dùng GameModeBase riêng để tránh sinh thêm quần đảo ở cùng vị trí. Bản đồ mặc định của game vẫn là Entry.

![Địa hình khảo sát trong UE5](Landscape.png)

- **Vàng** đánh dấu tim tuyến C++ và dải đất dọc đường mòn. **Xanh lam** đánh dấu lòng suối. Viền sáng là mép suối. Các đường đồng mức cách nhau 2 m.
- Màu từ `M_BinhMinh_Survey` và `T_BinhMinh_Reference` là lớp đối chiếu cố định, không dịch theo spline khi sửa. Đây là bản kiểm tra hình học. Chưa rải PCG, tạo bọt nước hay thay vật liệu gameplay.
- Tìm hai actor `Trail - Bamboo ford` và `Trail - Bypass` trong Outliner. Cả hai là instance của [BP_TrailSpline](../../Content/OceanPCG/BP_TrailSpline.uasset) và có tag `Trail`. Chọn thành phần `TrailPath` để xem điểm. Đường chính xuống lòng suối ở đoạn cuối theo đúng đường gốc. Đường đèo phía nam nằm ngoài ô.
- Ô kiểm tra rộng 80 × 60 m. X từ −125 đến −45 m hướng Bắc, Y từ −110 đến −50 m hướng Đông. Lưới mở rộng đến 88,9 × 63,5 m để đủ 7 × 5 component, mỗi component 127 × 127 quad. Hai đầu spline phía ngoài cách mép lưới 25 cm. Giới hạn 180 cm để trừ cây thuộc Task 2.

## Đối chiếu v1.5

Ảnh gốc mới chụp ở 1920 × 1080 bằng `OceanStills` trên Entry với các dòng tương ứng của [ReviewViews.txt](../../Tests/ReviewViews.txt). [Đường rừng](Task1_ref04.png) · [Chân tre](Task1_ref05.png) · [Thác Mây](Task1_ref06.png) · [Toàn đảo](Task1_ref09.png).

[480 khung hình đo riêng](baseline-720p.txt) trên Apple M1 Pro 16 GB, Metal SM5, 1280 × 720, tỷ lệ 100%. Hai lượt cho mỗi cảnh, mỗi lượt bỏ 12 khung làm nóng và giữ 40 khung. Kết quả này là mốc v1.5 của game gốc, chưa đo bản Windows.

| Vị trí | Trung vị (ms) | P95 (ms) |
|---|---:|---:|
| Rừng tre | 21,64 | 24,30 |
| Ven suối | 22,59 | 24,23 |
| Mép sóng | 13,98 | 15,55 |
| Chuyển ô rừng | 21,32 | 23,01 |
| Chuyển ô suối | 22,63 | 23,81 |
| Chuyển ô bờ cát | 13,88 | 14,97 |

## Kiểm tra sau khi mở lại map

Lượt chạy riêng với `-Verify` trên map đã lưu hoàn thành 280.311 lần dò dọc trục Z, 0 lần hụt đất và 0 lần chạm nhầm actor. Một Landscape, hai spline có đúng tag, đủ 35 component. [Bảng đo chi tiết và tọa độ điểm sai lệch lớn nhất](verification.csv).

| Hạng mục | Số mẫu | P95 | Lớn nhất |
|---|---:|---:|---:|
| Đất khô cao hơn 1,5 m và Normal.Z > 0,72 | 56.089 | 0,119 cm | 1,106 cm |
| Tập con gần đường có Normal.Z > 0,85 để thử cọc | 3.491 | 0,066 cm | 0,582 cm |
| Bờ suối hai bên | 1.282 | 1,322 cm | 4,665 cm |
| Điểm nối các component | 216 | 0,070 cm | 0,216 cm |
| Đỉnh lưới đất v1.5 | 40.247 | 0,151 cm | 4,071 cm |
| Pháp tuyến trên cùng khoảng lấy mẫu 1 m | 40.247 | 0,139° | 1,175° |
| Độ lệch tim spline theo trục Đông | 778 | 0,164 cm | 0,248 cm |
| Chênh cao spline và mặt va chạm | 778 | 0,857 cm | 2,081 cm |

Ngưỡng đề xuất của Task 1 là P95 ≤ 3 cm trên đất đi được và tối đa 5 cm tại vị trí thử cọc. Đã đạt cả hai. Phép đo cọc chỉ thử nền bằng tia thẳng đứng, chưa có cơ chế xây dựng. Các nhóm có thể trùng mẫu.

**Lưu ý cho bước tiếp theo** — chân vách thác ở X ≈ −118 m có chênh cao tới 4,67 cm ngay mép nước. Pháp tuyến tam giác va chạm so với pháp tuyến làm mượt của game có P95 5,02° và chênh cục bộ tới 64,47° trên vách. Khi chọn chỗ mọc cây, kiểm tra riêng sát ngưỡng dốc và lòng suối. Nên dùng cùng khoảng lấy mẫu cho hai bên khi so sánh độ dốc.

## Tệp và khả năng kiểm tra lại

- [Công cụ Editor](../../Source/OceanSurvivalEditor/OceanTerrainExportCommandlet.cpp) lấy dữ liệu sau khi khắc lòng suối. [Cầu nối chỉ biên dịch cho Editor](../../Source/OceanSurvival/World/OceanTerrainReference.cpp) lấy điểm từ chính `terrain()` và `Mesh::land`. Bản đóng gói không sử dụng cầu nối này.
- [Dữ liệu R16](BinhMinh.r16) và [mốc tọa độ](BinhMinh.json) chứa 890 × 636 mẫu cao độ, tổng cộng 566.040 mẫu. Giải mã độc lập toàn bộ file cho sai lệch tối đa dưới 0,63 mm so với hàm địa hình gốc. Đây là sai số lượng tử hóa tại đỉnh. Bảng trên đo mặt va chạm sau nội suy.
- Chạy commandlet `-run=OceanTerrainExport -Verify -NullRHI` để mở map đã lưu, kiểm tra và ghi bảng đo vào `Saved/Task1/verification.csv`. `-HeightOnly -NullRHI` xuất lại dữ liệu vào Saved. Chế độ tạo map dùng `-AllowCommandletRendering`, từ chối ghi đè map đã có. Trên máy Mac này công cụ tắt sương thể tích riêng trong tiến trình tạo để tránh lỗi renderer khi gộp lớp Landscape.
- [Dữ liệu đo 720p](baseline-720p.txt) có thể kiểm lại bằng `python3 Tests/report-performance.py Docs/Task1/baseline-720p.txt` từ thư mục dự án. Đã chạy 37 kiểm thử mô phỏng và 3 bài UE Automation cho nội dung, ngón tay và hình học. Tất cả đạt.

