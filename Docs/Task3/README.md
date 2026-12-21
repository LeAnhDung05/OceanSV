# Đá Tầng 0 trên tuyến Thác Mây

**Đảo Bình Minh · Ô thử 80 × 60 m · Unreal Engine 5.9 · Seed 150204**

Mở `/Game/OceanDev/L_BinhMinh_PCG_Test`. Chọn **Binh Minh - PCG Survey 80x60 m** trong Outliner. Map có sẵn 41 viên đá mới. Nhấn **Generate** trên PCG Component để chạy lại. Chọn volume làm đối tượng Debug trong `/Game/OceanPCG/PCG_BinhMinh_5Tang`. Mở node **08 T0** để xem `PCG_RockExclusion`. Dùng Data Inspector xem các đầu ra dưới đây.

![Viền vàng bao vùng tránh của đá mới. Chấm xanh là điểm có thể trồng cây sau khi trừ tất cả các vùng đá.](Rocks.png)

Viền vàng thể hiện hình chiếu của vùng tránh quanh **41 viên đá mới**. Chấm xanh là các điểm còn lại sau khi trừ cả 838 vị trí đá cũ. Để hình dễ đọc, ảnh không vẽ viền của đá cũ. Lớp kiểm tra chỉ xuất hiện trên bản đồ chụp ảnh.

| Ảnh chụp UE5 cùng góc máy | Cảnh v1.5 | Có thêm Tầng 0 |
|---|---|---|
| Rừng tre | [Trước](PriorForestStone.png) | [Sau](ForestStone.png) |
| Sườn dốc ven suối | [Trước](PriorRiverside.png) | [Sau](Riverside.png) |

Các ảnh rừng dùng chế độ OceanStills của game trên Mac, Metal SM5, 1920 × 1080. Hai ảnh sau chụp trong bản sao tạm giữ lại các mesh do PCG tạo. Bản sao ẩn Landscape khảo sát và dùng địa hình, cây, ánh sáng cùng camera của game v1.5. [Góc máy và thời gian](views.txt) giữ nguyên giữa mỗi cặp. Một số lá cũ còn che đá. Map khảo sát chính giữ nền địa hình màu để xem từng lớp.

## Kiểm tra graph

| Đầu ra | Số lượng | Điều kiện |
|---|---:|---|
| Plantable | 7.728 | Giữ nguyên kết quả [Task 2](../Task2/README.md) |
| RockCandidates | 608 | Mật độ ngẫu nhiên trong khoảng 0,92–1 |
| RockPruned | 80 | Self Pruning với nửa chiều rộng 200 cm |
| Rocks | 41 | 14 SM_Crag, 11 SM_Boulder, 16 SM_MossSlab |
| RockExclusionMask | 879 | 41 mới và 838 cũ, gồm 34 tâm ngoài ô có vùng tránh cắt biên |
| RockFree | 2.132 | Difference ở chế độ Binary và Discrete trên hình chiếu vùng tránh |

- [OceanRockFit](../../Source/OceanSurvival/World/OceanRockFit.cpp) ưu tiên đá tảng ở vị trí đủ rộng. Nếu bị vướng, thử kích thước gọn hơn và các mesh còn lại, giữ tỷ lệ 0,7–1,8. Tâm cách nhau ít nhất 400 cm theo mặt phẳng ngang. Góc quay ngẫu nhiên 0–360°. Độ hạ 20–50 cm được giới hạn theo chiều cao mesh để giữ ít nhất 10 cm phía trên mặt đất tại tâm theo hộp bao. Static Mesh Spawner đọc thuộc tính `RockMesh`.
- Nhánh vùng tránh lấy hộp bao cục bộ từ chính mesh, nhân tỷ lệ rồi mở **90 cm mỗi phía** theo trục đã xoay. `RockExclusionMask` giữ kích thước 3D. Riêng nhánh Difference kéo dài vùng theo Z để tránh bỏ sót ở dốc. Kiểm tra độc lập từng tâm trong `RockFree` cho **0 điểm lọt vào vùng tránh**. Chưa có thân tre Tầng 1–2 để thử nghiêng và gió.
- `DA_BinhMinh_RetainedRocks` lưu đá v1.5 và đá rêu của các mảng nền kế bên, gồm cả biến thể xa và gần. Chỉ dùng chúng để chặn vị trí. Biên ô hiện có đá C++ lân cận. Khi mở rộng PCG sang ô thứ hai cần truyền thêm các vùng đá PCG của ô đó. Nếu đổi nguồn C++ hoặc mesh cũ, phải cập nhật dữ liệu tĩnh trước khi dùng lại. Phép kiểm tra đọc lại nguồn và đối chiếu với vùng tránh đã sinh.
- [Kết quả từng mesh](rocks.csv) dùng cm. Hai lượt chạy xóa cache và lần mở lại map đều cho cùng vị trí, hướng, tỷ lệ, seed và kích thước. Khoảng cách tâm nhỏ nhất 475,17 cm. Từ hộp bao đến tim đường gần nhất 223,48 cm. Khoảng hở tới bờ suối đo dọc trục Y nhỏ nhất 100,04 cm. Hai phép đo mép lấy mẫu mỗi 1 cm. 10.710 phép dò từ các đỉnh mesh tới Landscape xác nhận mỗi viên đều có đỉnh nằm trên và dưới mặt đất.
- [Công cụ kiểm tra](../../Source/OceanSurvivalEditor/OceanRockSurvey.cpp) dùng `-run=OceanPCGSurvey -Verify -Rocks -NullRHI`, xuất `Saved/Task3/rocks.csv`. `-Rocks -Preview` tạo map chụp sơ đồ, thêm `-Close` để tạo bản sao chụp cùng cảnh game. `-InstallRocks` là lệnh ghi graph và map khi nâng cấp từ Task 2. Không cần chạy để kiểm tra.
- 280.311 phép dò địa hình của Task 1 giữ nguyên kết quả. Đạt 37 kiểm thử mô phỏng và 3 bài tự động UE. Static Mesh Spawner tắt va chạm ở ô thử. Map khởi động, điều khiển, chặt cây và bản lưu giữ nguyên. Chưa tích hợp vào va chạm của game chính, chưa đo FPS trên Windows.
