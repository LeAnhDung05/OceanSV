# Rừng Đảo Bình Minh · Tầng 1 và 2

**Task 4 · UE 5.9 · Ô thử 80 × 60 m trên tuyến Thác Mây · Seed 150204**

Mở `/Game/OceanDev/L_BinhMinh_PCG_Test` trong Editor. Map đã lưu 176 cây và thân tre cùng 41 viên đá từ Task 3. Chọn **Binh Minh - PCG Survey 80x60 m** trong Outliner và nhấn **Generate** để chạy lại. Mở `/Game/OceanPCG/PCG_BinhMinh_5Tang`, vào node **10 T1 + T2 Binh Minh forest** để xem `PCG_BinhMinh_Forest`. Chọn PCG Component của volume làm đối tượng Debug. Data Inspector hiển thị các đầu ra trong bảng bên dưới.

![Ô thử nhìn từ trên cao, chỉ hiện các mesh PCG](Forest.png)

## Ảnh đối chiếu

| Góc máy UE5 | [Task 3](../Task3/README.md) | Task 4 |
|---|---|---|
| Khóm tre ven suối | [Trước](T0BambooBrook.png) | [Sau](BambooBrook.png) |
| Chân tre trên dốc | [Trước](T0BambooRoots.png) | [Sau](BambooRoots.png) |
| Đường mòn | [Trước](T0BambooTrail.png) | [Sau](BambooTrail.png) |
| Thung lũng | [Trước](T0Inland.png) | [Sau](Inland.png) |

[Tán rừng](SunCanopy.png) · [Dương xỉ gần Thác Mây](ThacMay.png) · [Bãi cát](CheckSand.png) · [Thông số góc chụp](views.txt)

Các ảnh dùng chế độ OceanStills của UE5 ở 1920 × 1080 trên bản sao tạm. Cùng vị trí máy, hướng nhìn, giờ và FOV cho từng cặp. Map chụp ẩn nền khảo sát và hiển thị địa hình, suối, đá và cây cũ của cảnh v1.5. Cây mới nhận vật liệu động của đảo khi mở bản sao có tag OceanForestPreview. Map khảo sát chính vẫn dùng màu địa hình để kiểm tra từng lớp. Thác và vật liệu lá giữ nguyên trong Task 4.

## Từ nền đến từng khóm

| Đầu ra | Số điểm | Kiểm tra |
|---|---:|---|
| RockFree | 2.132 | Nhận từ Difference Binary của Task 3. Nhánh rừng giữ cao độ từ 242 cm theo Flora.h để chừa bãi cát. Không đổi ngưỡng nền 150 cm. |
| Canopy | 12 | 5 SM_Canopy, 5 SM_Fig, 2 SM_Cinnamon. Đỉnh mesh cao 13,38–19,54 m so với gốc, nghiêng 3–8°. |
| TreeFerns | 38 | SM_TreeFern phân bố thưa dưới tán. |
| StandSites | 167 | Tâm khóm dự tuyển. Tránh cạnh ô, tán cao và dương xỉ thân gỗ. |
| ProjectedCulms | 1.503 | Copy Points chín ô 45 cm, lệch mỗi trục XY tối đa 25 cm. Nghiêng hai trục ±4–7°, scale Z 0,85–1,25. Projection giữ góc và tỷ lệ. |
| OffRock | 1.007 | Difference Binary lần 2 trên từng chân tre với hình chiếu của 879 vùng tránh. |
| Pruned | 809 | Self Pruning loại gốc quá gần nhau. |
| BambooCenters | 23 | Tâm khóm đã duyệt cho bước rải cây bụi tiếp theo. Khoảng cách tâm tối thiểu 530 cm. |
| Bamboo | 126 | 14 khóm 5 thân, 7 khóm 6 thân và 2 khóm 7 thân. Mỗi khóm có thể giữ tối đa 9 thân. |

- [Tạo mesh đơn](../../Source/OceanSurvivalEditor/GroveAssets.cpp) từ ba thân trong tám thân của SM_Bamboo. Mỗi mesh giữ đốt, rễ, bẹ và cành riêng. Trục giữa được đưa về Z trước khi nghiêng. Các asset mới là SM_Bamboo_Culm, SM_Bamboo_Culm_B và SM_Bamboo_Culm_C trong OceanGrove.
- [Bộ lọc vị trí](../../Source/OceanSurvival/World/OceanForest.cpp) kiểm tra lại độ dốc, đường mòn, lòng suối, vật cản và thân nghiêng. Mỗi đoạn dọc trục thân được kiểm với hộp bao đá đã xoay và cộng biên theo độ cao từ Wind.hlsl. Kiểm theo gió cực đại của vật liệu với Breeze ≤ 1,8, Gale ≤ 1, không giả định riêng một hướng thổi. Loại thân vi phạm trước khi chọn khóm đủ 5 thân. Đánh giá này áp dụng cho thân chính, không kiểm mọi lá hay cành.
- [Kiểm tra độc lập](../../Source/OceanSurvivalEditor/OceanForestSurvey.cpp) dùng từng transform thực tế của bảy nhóm mesh. Lấy mẫu trục tre mỗi 6 cm, cộng nửa bước để bao khoảng giữa hai mẫu. Không phát hiện thân chạm vùng đá. Sai lệch Z lớn nhất ở gốc so với Landscape là 0,083 cm. Gốc gần tim đường nhất cách 210,33 cm. Mọi nhóm đều bật Cast Shadow, Cull 0/0, WPO Disable 3500 cm. Dùng LOD hiện có trên Mac SM5. Nanite và vật liệu chung thuộc chặng tiếp theo.
- [Từng cây](forest.csv) · [Tâm khóm](stands.csv) · [Tọa độ vi phạm sau lọc](violations.csv). Chạy `-run=OceanPCGSurvey -Verify -Forest -NullRHI` để kiểm tra lại và xuất CSV ở Saved/Task4. `-Forest -Preview` tạo bản sao chụp tổng quan. Thêm `-Close` để tạo bản sao chụp cùng thế giới v1.5. Lệnh `-InstallForest` chỉ dùng khi nâng cấp từ Task 3.
- Sau khi xóa cache và mở lại map, kết quả vị trí, tỷ lệ, góc và seed giữ nguyên. Các điểm đá của Task 3 và 280.311 phép dò địa hình của Task 1 giữ nguyên. Đạt 37 kiểm thử mô phỏng cùng 3 bài tự động UE5. Không đổi bản đồ khởi động, input, tài nguyên chặt cây hay lưu game. Các mesh PCG trong ô thử tắt collision. Chưa thay vật cản hoặc cây v1.5 trong gameplay.

## Thời gian khung hình

Mac M1 Pro, Metal SM5, 1280 × 720, tỷ lệ kết xuất 100%. Chế độ game trong Editor chạy ngoài màn hình. Mỗi góc có hai lượt, mỗi lượt bỏ 12 khung đầu rồi ghi 40 khung đứng và đi. P95 dùng mẫu thứ 76 theo thứ tự tăng dần trong 80 mẫu. FPS quy đổi từ trung vị thời gian khung hình. Đây là phép đo ngắn trên bản sao thử có cả rừng cũ và cây PCG. Chưa đo bản đóng gói Windows.

| Cảnh | Trung vị | P95 | FPS quy đổi |
|---|---:|---:|---:|
| Đường mòn | 21,93 ms | 23,00 ms | 45,6 |
| Bên suối | 21,78 ms | 22,78 ms | 45,9 |
| Bãi biển | 19,61 ms | 20,58 ms | 51,0 |

[240 mẫu thời gian](frame-times.csv) · [Góc máy kiểm thử](bench-views.txt)
