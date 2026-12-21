# Kiến trúc bản thử nghiệm

## Bán đảo phía nam v1.5

Đảo Bình Minh mở rộng về phía nam, chung mã đảo 0 và chung sổ khám phá với khu xuất phát. Dữ liệu định vị bản đồ, người chơi, bè và vật thể đều lấy độ cao từ `terrain()`. Đường qua đèo dùng cùng đường trục `passEast()` cho nền đất, khoảng trống giữa cây và cỏ lề đường.

Hệ thống giữ 1.096 chỉ số tài nguyên cũ và nối 180 vị trí mới phía nam. Vị trí cá gặp bờ mới được chuyển ra vùng nước sâu. Khi đọc bản lưu OSV1, game dời bè bị kẹt trong vùng đất mới về mặt nước lân cận và giữ người lái trên bè. Bộ đếm thời gian của tài nguyên mới khởi tạo riêng. Lần ghi sau dùng OSV2. Bản v1.4 không đọc được OSV2.

Sáu vật liệu của bản này có hậu tố `15`. Khi thiếu `T_Surf15`, lệnh `OceanPrepare` tạo bộ mặt nạ 1.024 × 1.024 gồm bốn kênh từ `SurfAtlas.h`. Mặt biển, dòng chảy và đất đá dùng các tỷ lệ lấy mẫu riêng. Vật liệu của lưới cây và đá được thay khi tạo cụm trong game. Trình tạo giữ nguyên các lưới và Control Rig hiện có. Chi tiết đo nằm ở [Hiệu năng v1.5](HieuNang15.md).

## Cảnh đảo v1.4

- `OceanPrepare` tạo sáu vật liệu có hậu tố `14` trong `Content/OceanMaterials` và 69 Static Mesh trong `Content/OceanGrove`. Trình tạo bỏ qua tài nguyên đã có. Giữ bản sao các chỉnh sửa thủ công trước khi cần tạo lại tài nguyên.
- `GroveAssets.cpp` chuyển dữ liệu từ `Island.osm` thành lưới, chia mặt lá và phần đặc, bảo toàn màu đỉnh cùng trọng số gió. 39 mẫu có thêm hai mức chi tiết do UE tạo. Khoảng cách đổi loài theo ô rừng và kích thước đổi lưới trên màn hình hoạt động độc lập.
- `OceanWorld.cpp` gom các cây cùng mẫu thành Instanced Static Mesh theo vùng 56 m. Mỗi ô 14 m vẫn chọn mức chi tiết theo khoảng cách. Cỏ, lá mục và bụi sát đất dùng 25 ô 5 m quanh người chơi. Mỗi cây có pha gió và tỷ lệ riêng.
- `Scenery.cpp` chia nền đảo thành mảnh tối đa 96 × 96 ô. Các mảnh kề nhau lấy chung tọa độ ở biên. Lưới biển dày nhất quanh người chơi, còn lớp bọt sát bờ chỉ được tính ở độ sâu dưới 3,6 m. Xem [kết quả kiểm tra](HieuNang14.md).

## Các lớp chính

| Vị trí | Vai trò |
|---|---|
| `Source/OceanSurvival/Core/Archipelago.cpp` | Tính độ cao, sóng, vị trí tài nguyên, chuyển động cá và cua. |
| `Core/Survival.h`, `Core/Survival.cpp` | Trạng thái người chơi, công thức, vận động, thể lực, chỉ số sống còn, hồi sinh và mục tiêu. |
| `Core/Interaction.cpp` | Xác định mục tiêu, thu thập, sử dụng, chế tạo, kiểm tra địa hình và xây dựng. |
| `Core/Save.cpp` | Mã hóa và kiểm tra phiên bản, kích thước, giới hạn giá trị, tham chiếu nhà và bè, tổng kiểm tra. |
| `Visuals/Explorer.h` | Tính tư thế toàn thân, chuyển động chân, tay giữ dụng cụ, độ dài cần camera. |
| `Core/Flora.h` | Tạo cây theo địa hình, quản lý độ chi tiết và vị trí thân cây. |
| `Gameplay/OceanPawn.*` | GameMode, nhân vật, camera, phím, màn hình và ô lưu Unreal. |
| `World/Scenery.*` | Tạo lưới địa hình, mô hình, công cụ, công trình và mặt biển. |
| `World/OceanWorld.*` | Chiếu sáng, khí quyển, sương mù, sóng, động vật, âm thanh, bóng xem trước công trình. |
| `UI/OceanHUD.*` | Giao diện tiếng Việt trên Canvas, menu, chỉ số, kho đồ, la bàn và hải đồ. |
| `Source/OceanSurvivalEditor` | Tạo vật liệu trong Editor hoặc bằng lệnh `-run=OceanPrepare` trước khi đóng gói. |

Thư mục `Core` chỉ dùng C++20 và thư viện chuẩn. Hướng bắc là +X, hướng đông là +Y, cao độ tính bằng mét. Lớp Unreal đổi sang centimet. Mô phỏng chia thời gian thành các bước tối đa 1/60 giây. Tạm dừng, hải đồ và túi đồ dừng mô phỏng. Một ngày kéo dài 20 phút. Thời điểm bắt đầu là 08 giờ.

## Thế giới

| Địa điểm | Tâm X, Y theo mét | Bán kính tham chiếu |
|---|---|---|
| Đảo Bình Minh | −175, −90 | 146 m |
| Đảo San Hô | 260, 140 | 92 m |
| Đảo Mỏm Đá | 200, −415 | 78 m |

Vùng biển có biên ±1.000 m theo hai trục. Vị trí xuất phát là (−31, −90). Mặt biển lấy mẫu dày ở gần và thưa ở xa. Hàm `sea` điều khiển độ cao, độ nghiêng bè, ngưỡng bơi và lặn. Va chạm với địa hình, thân cây và vách nhà do mô phỏng giải quyết. Điều khiển bè có quán tính và chặn bãi cạn. Phần này chưa mô phỏng trọng tải, gió hay sức nổi nhiều điểm bằng Chaos.

Địa hình ba đảo cùng tồn tại trong bộ nhớ. Thực vật chia theo ô 28 m với bốn mức chi tiết. Các tài nguyên tĩnh khác chia nhóm 32 đối tượng, chỉ tạo lại nhóm có thay đổi. Cá và cua chỉ vẽ trong vòng 80 m. Mặt biển cập nhật tối đa 30 lần mỗi giây. Số FPS thực tế cần đo trên máy có UE5.

Hải đồ màu lấy mẫu trực tiếp hàm `terrain`. Khi đổi hàm địa hình hoặc vị trí đảo, tạo lại ảnh bằng C++20 và libpng. Chạy từ thư mục gốc trên macOS có `pkg-config` và libpng.

```sh
clang++ -std=c++20 -O3 -I Source/OceanSurvival/Core \
  Source/OceanSurvival/Core/Archipelago.cpp Tools/BakeChart.cpp \
  $(pkg-config --cflags --libs libpng) -o /tmp/bake-ocean-chart
/tmp/bake-ocean-chart Content/Art/chart.png
```

![Hải đồ tạo từ mô phỏng](../Content/Art/chart.png)

## Tài nguyên và tích hợp

Game dùng `/Engine/Maps/Entry` làm bản đồ khởi động. `AOceanGameMode` sinh nhân vật ở vị trí định sẵn. Nhân vật tạo `AOceanWorld` khi bắt đầu chơi. Không cần Starter Content hay bộ asset mua ngoài. Chỉ áp dụng một GameMode này trong bản thử nghiệm.

Mô hình sử dụng màu đỉnh và plugin [Procedural Mesh Component](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Plugins/ProceduralMeshComponent/UProceduralMeshComponent). Trong phiên bản cũ, module Editor chỉ tạo vật liệu còn thiếu trong `Content/OceanMaterials`. V0.5 dùng `M_Shore` cho vật thể cơ bản, `M_Light` cho lửa và xem trước xây dựng, `M_Tropics05` cho thân cây, đá và nhân vật, `M_Leaves05` cho lá, `M_Coast05` cho mặt đất, `M_Flow05` cho suối và thác, `M_Water02` cho biển và `M_Cirrus02` cho bầu trời. Xem [chi tiết đồ họa](DoHoa.md). Các tệp .uasset này được tạo trên máy UE. Thư mục vật liệu được cấu hình luôn đóng gói. Màu đỉnh của nước có kênh alpha riêng.

Các ô cây giữ hai phần lưới. Mục 0 chứa thân cây, đá và vật liệu đặc. Mục 1 dùng vật liệu lá hai mặt. Khi thay đổi mức chi tiết, mỗi phần lưới được cập nhật hoặc xóa riêng. Các kênh UV2 và UV3 mang vị trí, độ mềm, pha gió hoặc thông tin dòng chảy. Đồng hồ vật liệu cập nhật theo khung hình hiển thị. Lưới biển do CPU tính có giới hạn cập nhật riêng.

Tư thế cầm ở góc thứ nhất được ánh xạ trong `island::loadout`. Khi dùng giáo và dừa, lưới hai tay nằm chung trong một thành phần và ẩn tay trái độc lập. Hoạt ảnh ăn chỉ tiếp diễn trên màn hình, việc tiêu vật phẩm vẫn do `Game::use` quyết định. `handClearance` thu tay theo hình học dùng cho va chạm và giảm khoảng cách từ tay tới camera. Kích thước chiếu của vật cầm được duy trì trong lúc thu tay.

Ba ảnh JPEG ở `Content/Art` lấy từ tranh trong GDD người dùng cung cấp. Ảnh vùng đảo, trại đêm và bão lần lượt dùng cho tiêu đề, tạm dừng và hồi sinh. Chúng cùng ảnh PNG hải đồ được lưu dưới dạng dữ liệu UFS và [đọc khi chạy](https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Engine/FImageUtils/ImportFileAsTexture2D). Khi Editor hỏi nhập JPEG hoặc PNG làm asset mới, có thể bỏ qua. Tệp gốc cần được giữ nguyên.

Đã có các hàm cho Blueprint gọi hoặc đọc trên `AOceanPawn`, gồm `SaveRun`, `LoadRun`, `HealthPercent` và `IslandMask`. Gameplay hiện nằm trong C++. Dự án chưa kèm Blueprint đồ họa.

## Tệp lưu

Dữ liệu nằm trong `UOceanRecord` với tên ô `BeyondTheHorizon_01`. Bản ghi mới mang mã OSV2, giá trị little-endian, cờ tiến trình, túi đồ, tọa độ, góc nhìn, công trình, điểm hồi sinh, trạng thái bè và thời gian mọc lại. FNV-1a dùng phát hiện lỗi dữ liệu. Hàm đọc chỉ thay thế phiên chơi sau khi hoàn tất kiểm tra. Cần đổi phiên bản hoặc viết hàm chuyển đổi trước khi đổi thứ tự tài nguyên, danh sách vật phẩm hoặc cấu trúc tệp.

V0.4 giữ thứ tự tài nguyên OSV1 bằng cách dùng cao độ cũ khi gieo tài nguyên. Mọi cao độ hiển thị và va chạm đều lấy từ địa hình mới. Khi đọc bản lưu cũ, nhân vật nằm dưới đất hoặc từng đứng trên mặt đất nay đã đào thành lòng suối sẽ được đặt lên cao độ mới. Vị trí nhà cũ có thể gặp sườn dốc mới. Nón, khoảng cách máy quay và chế độ góc nhìn là tùy chọn của phiên hiện tại.

## Phạm vi còn lại

Ưu tiên tiếp theo là xác minh bản chạy Windows và đo trên máy mục tiêu. Sau đó cần tinh chỉnh PBR, chuyển động toàn thân, vật lý biển, hiệu ứng môi trường, xây dựng theo module, streaming và AI động vật. Phạm vi hiện tại chưa có thời tiết động, bản đồ 16 × 16 km, nhiệm vụ cốt truyện, tàu lớn hay chơi mạng.
