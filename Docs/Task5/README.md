# Rừng Đảo Bình Minh · Tầng 3, 4 và 5

**Task 5 · UE 5.9 · Ô thử 80 × 60 m trên tuyến Thác Mây · Seed 150204**

Mở `/Game/OceanDev/L_BinhMinh_PCG_Test` trong Editor. Map giữ nguyên toàn bộ kết quả T0–2 của Task 3–4 (41 viên đá mới, 176 cây tán cao, dương xỉ thân gỗ và thân tre) và bổ sung **3.359 cá thể** tầng thấp từ subgraph `/Game/OceanPCG/PCG_BinhMinh_Understory`. Chọn **Binh Minh - PCG Survey 80x60 m** trong Outliner và nhấn **Generate** để chạy lại (tự làm sạch và sinh trùng khớp, không cộng dồn). Mở `/Game/OceanPCG/PCG_BinhMinh_5Tang`, chọn node **11 T3-T5 Binh Minh understory** và dùng Data Inspector để xem riêng ba đầu ra `Understory`, `Grass` và `Debris`.

![Ô thử map PCG thuần ở cự ly gần trên tuyến đường mòn, không ghép nền v1.5](UnderstoryPCG.png)

## Ảnh đối chiếu UE5 (trước và sau)

| Góc máy UE5 | [Task 4](../Task4/README.md) (Trước) | Task 5 (Sau) |
|---|---|---|
| Đường mòn | [Trước](T4BambooTrail.png) | [Sau](BambooTrail.png) |
| Gốc tre | [Trước](T4BambooRoots.png) | [Sau](BambooRoots.png) |
| Đá phủ rêu | [Trước](T4ForestStone.png) | [Sau](ForestStone.png) |
| Ven suối | [Trước](T4BambooBrook.png) | [Sau](BambooBrook.png) |
| Chân Thác Mây | [Trước](T4ThacMay.png) | [Sau](ThacMay.png) |
| Bãi cát | [Trước](T4CheckSand.png) | [Sau](CheckSand.png) |
| Sườn suối gần đá | [Trước](T4Riverside.png) | [Sau](Riverside.png) |

[Thông số góc chụp](views.txt) · [Ảnh map PCG thuần (không ghép v1.5)](UnderstoryPCG.png)

Các ảnh đối chiếu dùng chế độ OceanStills của UE 5.9 ở 1920 × 1080 trên bản sao xem thử có tag `OceanForestPreview` và `OceanUnderstoryPreview`. Trong bản sao xem thử này, cây T1–4 nhận gió/độ ẩm động từ vật liệu của đảo, đèn mặt trời bật `ContactShadowLength = 0,06`, và lớp nền v1.5 từ `Visuals/ForestFloor.h` được bỏ qua bên trong ô khảo sát 80 × 60 m (chỉ giữ `MossSlab` thuộc `RetainedRocks`) để không rải trùng cỏ/lá lên tầng PCG mới. Bản game chính và hai đảo còn lại giữ nguyên 100%, không tắt bất kỳ thảm thực vật nào.

## Kết quả sinh và kiểm tra từng tầng

| Đầu ra / Tầng | Số lượng | Phân bố loài & Kiểm tra chính |
|---|---:|---|
| T0–2 (Task 2–4) | 41 đá · 176 cây | Giữ nguyên tuyệt đối: 41 đá mới (`14 SM_Crag, 11 SM_Boulder, 16 SM_MossSlab`), 879 vùng tránh `RockExclusionMask`, 12 tán cao, 38 dương xỉ thân gỗ, 126 thân tre trong 23 khóm (`0` chạm đá). Trùng khớp từng dòng với CSV Task 3–4. |
| `Understory` (Tầng 3) | 674 | `316 SM_RavineFern`, `212 SM_Fern`, `88 SM_GingerSpray`, `54 SM_Taro`, `3 SM_Heliconia`, `1 SM_Banana`. Tách 2 spawner: **670** bụi lá thấp tương tác (`OceanT3` + `OceanFoliageInteractive`) và **4** điểm xuyết tán rộng (`OceanT3` + `OceanT3Accent`). **562** bụi ôm chân đá trong vành 0–90 cm ngoài lõi đá thật (`0` gốc xuyên lõi 879 đá mới + `DA_BinhMinh_RetainedRocks`), **185** bụi vùng ẩm ven suối/Thác Mây. Gốc gần tim đường nhất: **204,42 cm** (≥ 180 cm). |
| `Grass` (Tầng 4) | 2.276 | `647 SM_ShadeGrass`, `588 SM_Sedge`, `567 SM_FineGrass`, `474 SM_WoodSorrel`. Lấy từ `GrassBase` trước khi trừ đường 180 cm, đo `Distance` (Center–Center) tới tim cả 2 spline `Trail` và `Attribute Remap` đường cong: **0** điểm trong `0–140 cm`, **70** điểm ở dải mép `140–180 cm`, **269** điểm ở `180–380 cm`, **1.937** điểm sâu trong rừng (tỷ lệ giữ mẫu ở rìa `140–380 cm` đạt **0,575** so với **0,217** sâu trong rừng — gấp 2,65 lần, có khoảng trống tự nhiên). Điểm gần tim đường nhất: **140,46 cm**. Giữ bãi cát `Z < 242 cm` hoàn toàn mở. |
| `Debris` (Tầng 5) | 409 | `232 SM_BambooMat`, `116 SM_Litter`, `58 SM_Gravel`, `3 SM_Windfall`. Copy Points trong vành 180–350 cm quanh 23 `BambooCenters` và các điểm rìa đường, chiếu xuống Landscape, căn theo pháp tuyến (`min NormalDot = 0,99901`), lệch Z tối đa **0,8581 cm** (≤ ±1 cm), xoay yaw 0–360°. Toàn bộ 1.032 đỉnh/bộ khung dài 445 × 224 cm (sau tỷ lệ) của cả 3 `SM_Windfall` cách tim đường ít nhất **1.024,91 cm**, không chồng 10 thân đổ v1.5 có sẵn, không lơ lửng, không z-fighting và không che vật phẩm. |

## Cấu hình Static Mesh Spawner & Vật liệu tĩnh T5

| Tầng | Tag Component | Bóng | Cull Min / Max (cm) | WPO Disable (cm) | Kiểm tra thực tế |
|---|---|---|---|---:|---|
| 3 · Bụi | `OceanT3` (`OceanFoliageInteractive` / `OceanT3Accent`) | CastShadow=1, Dynamic=1, Contact=1 | 8000 / 11000 | 2500 | Đạt (NoCollision, giữ đúng slot vật liệu `Solid`/`Leaves`) |
| 4 · Cỏ | `OceanT4` | CastShadow=1, Dynamic=0, Contact=1 | 3500 / 5500 | 2000 | Đạt (`bCastDynamicShadow=0`, `bCastContactShadow=1`; đèn thử `"T0 - sun"` đặt `ContactShadowLength = 0,06`) |
| 5 · Lớp mục | `OceanT5` | CastShadow=0, Dynamic=0, Contact=0 | 1500 / 2200 | 0 | Đạt (`bEvaluateWorldPositionOffset=0`, 6/6 slot gán vật liệu tĩnh mới `M_Tropics15_Static` / `M_Leaves15_Static` không nối chân `WorldPositionOffset` và UV gió trên mesh = 0; không sửa asset cũ) |

- [Dữ liệu tầng 3](understory.csv) · [Dữ liệu tầng 4](grass.csv) · [Dữ liệu tầng 5](debris.csv) · [Danh sách vi phạm (0 dòng lỗi)](violations.csv)
- Kiểm tra tự động đọc lại map sau khi lưu, chạy Generate hai lượt có xóa cache PCG: số lượng, tọa độ, hướng, tỷ lệ, mesh và seed trùng khớp 100% giữa cả hai lượt và giữa lần mở lại map.
- Kiểm tra `OceanRockSurvey.cpp` đã giới hạn đúng tag `OceanT0`; `OceanForestSurvey.cpp` giữ đúng tag `OceanForest`.
- Các kiểm thử kèm theo đều đạt:
  - `-run=OceanPCGSurvey -Verify -Forest -NullRHI`: **Đạt** (0 lỗi trên toàn bộ T0–5).
  - `-run=OceanTerrainExport -Verify -NullRHI`: **Đạt** (`280.311` phép dò địa hình, `0` miss, `trail bits 3`).
  - Kiểm thử mô phỏng C++ (`./Scripts/test-core.sh`, cả thường lẫn ASan/UBSan): **37/37 đạt**.
  - UE Automation (`Automation RunTests OceanSurvival`): **3/3 đạt**, `0` cảnh báo, `0` lỗi.

## Thời gian khung hình (720p)

Mac M1 Pro, Metal SM5, 1280 × 720, tỷ lệ kết xuất 100%, chạy bản sao thử (`L_Task5_InForest`, có Contact Shadow 0,06 và bỏ trùng lớp nền `ForestFloor.h` trong ô 80 × 60 m). Dùng đúng ba góc trong [bench-views.txt](bench-views.txt), hai lượt mỗi góc, bỏ 12 khung đầu và đo 40 khung (80 mẫu/góc, P95 lấy mẫu thứ 76 tăng dần).

| Cảnh | Task 4 (Trung vị / P95) | Task 5 (Trung vị / P95) | Chênh lệch Trung vị | FPS quy đổi (Task 5) |
|---|---:|---:|---:|---:|
| Đường mòn (`Walk`) | 21,93 / 23,00 ms | 22,82 / 25,89 ms | +0,89 ms | 43,8 |
| Bên suối (`Brook`) | 21,78 / 22,78 ms | 21,74 / 24,00 ms | −0,04 ms | 46,0 |
| Bãi biển (`Shore`) | 19,61 / 20,58 ms | 20,30 / 21,68 ms | +0,69 ms | 49,3 |

[240 mẫu thời gian khung hình](frame-times.csv) · [Góc máy kiểm thử](bench-views.txt)

## Giới hạn hiện tại

- Ô thử vẫn tắt va chạm (`NoCollision`) trên các spawner PCG và chỉ rải trong ô 80 × 60 m Đảo Bình Minh; chưa thay thảm thực vật bản game chính và chưa rải toàn đảo.
- Cấu hình dự án đang dùng CSM (`r.Shadow.Virtual.Enable=0`) trên Mac Metal SM5 nên Contact Shadow 0,06 đã được xác minh trên Screen-Space Contact Shadows với CSM, chưa xác minh trên Virtual Shadow Maps (VSM) hoặc bản đóng gói Windows DX12.
- Chưa làm các hạng mục Task 6–8 (master material lá dùng chung, Nanite, RVT Ground Blending, cơ chế tay trái gạt lá `FoliageInteractive`).
