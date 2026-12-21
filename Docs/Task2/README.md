# Đảo Bình Minh · PCG trước khi rải cây

**Task 2 · UE 5.9 · Ô thử 80 × 60 m trên tuyến Thác Mây**

Mở `/Game/OceanDev/L_BinhMinh_PCG_Test`, chọn **Binh Minh - PCG Survey 80x60 m** trong Outliner. Mở `/Game/OceanPCG/PCG_BinhMinh_5Tang`. Chọn component của volume làm đối tượng Debug rồi nhấn **Generate**. Có thể xem từng đầu ra trong Data Inspector hoặc bật Debug trên node cần xem. Volume dùng **Generate On Demand**. Bấm Play chỉ hiện nền khảo sát của Task 1. Ảnh dưới đây có thêm lớp điểm kiểm tra được vẽ trong UE5 từ dữ liệu đã chạy, không lưu lớp này vào map.

![Phân bố mẫu và các vùng loại trừ](Masks.png)

[Phóng to đoạn đường mòn xuống suối](MasksDetail.png) · [Địa hình gốc](../Task1/Landscape.png)

**Chấm xanh lá** là vị trí đạt bộ lọc Task 2. Chấm vàng thuộc vùng đường mòn, đỏ thuộc vật cản cũ, xanh lam thuộc lòng suối, xám là đất thấp hoặc dốc. Màu thể hiện bước đầu tiên loại mẫu. Các chấm là điểm khảo sát. Chưa có cây hay đá mới.

## Kết quả chạy graph

| Đầu ra | Số điểm | Ý nghĩa |
|---|---:|---|
| Samples | 14.305 | Surface Sampler 3 điểm/m² trên Landscape, seed 150204 |
| AboveSea | 13.848 | Z > mực biển trung bình + 150 cm |
| Upland | 11.385 | Thành phần Z của vector hướng lên tại mặt đất > 0,72 |
| GrassBase | 10.314 | Trừ lòng suối trước khi chia nhánh cỏ |
| OffTrail | 9.819 | Trừ cả hai spline có tag Trail |
| Plantable | 7.728 | Trừ thêm các vùng cản từ bản v1.5 |
| TrailExclusion | 473 + 138 | Điểm dọc hai tuyến, lấy cách nhau 10 cm, không cộng vào tổng mẫu nền |

- Ba node Difference dùng Binary và Discrete. Kiểm riêng khoảng cách phẳng tới từng đoạn của hai spline. Điểm OffTrail gần nhất cách tim đường **194,32 cm**. Bounds mở 180 cm mỗi bên. Hộp bao của mẫu và độ cong khiến một số điểm ngoài 180 cm cũng bị loại. Nhánh GrassBase vẫn còn 107 điểm ở rìa 140–180 cm cho bước cỏ sau này.
- Không có điểm Plantable trong lòng suối, phạm vi 180 cm hoặc bán kính vật cản cũ. Đây là kết quả theo **tâm điểm** trong ô thử. Chưa kiểm giao hình học của thân tre với đá mới.
- `/Game/OceanPCG/DA_BinhMinh_Existing` chứa 801 lát cắt lòng suối và 390 vị trí cản lấy từ mô hình C++ v1.5, gồm vật cản ven suối, cây thân gỗ và cây cọ có thể chặt. Dữ liệu này cố định ở thời điểm xuất. Nếu thay đổi nguồn sinh thế giới, cần xuất lại dữ liệu cản. Hai spline và Landscape được đọc từ map mỗi lần chạy. Cọ vẫn được dành chỗ khi chờ mọc lại.
- Công cụ kiểm tra chạy hai lượt có xóa cache PCG ở giữa, so vị trí, hướng lên, kích thước và seed. Kết quả giống nhau. 280.311 phép dò Task 1 cũng cho dữ liệu giống lần trước. 37 kiểm thử mô phỏng và 3 bài tự động UE đạt trên Mac. Chưa đo FPS sau khi rải cây hoặc kiểm thử Windows.
- [Công cụ Editor](../../Source/OceanSurvivalEditor/OceanPCGSurveyCommandlet.cpp) chạy với `-run=OceanPCGSurvey -Verify -NullRHI` để kiểm tra map hiện có và ghi `Saved/Task2/samples.csv`. Chế độ kiểm tra không ghi đè map. Tùy chọn `-Preview` và `-Preview -Close` tạo map chụp ảnh riêng trong OceanDev. Không cần các map chụp ảnh để dùng graph.

