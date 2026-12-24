# Bản Fab đầu tiên của Ocean Survival

Số liệu lưu từ bản cũ. [Xem bản quần đảo hiện tại](CanhQuanFab.md).

Mở [ChoiThu.bat](../ChoiThu.bat) để vào game hoặc mở [OceanSurvival.uproject](../OceanSurvival.uproject) và bấm Play. Đi từ bãi xuất phát về phía nam khoảng 23 m để xem rừng tre. Đi theo hướng 140° để xem đá và cây dọc suối. Bản xem trước riêng OceanSV_DoHoa vẫn dùng các cảnh đã dựng sẵn.

[Kéo để so sánh sáu góc chụp trước và sau](Preview/Fab/SoSanh.html) · [Rừng tre](Preview/Fab/RungTre.png) · [Thác Mây](Preview/Fab/BoSuoi.png) · [Toàn đảo](Preview/Fab/ToanCanh.png)

## Kết quả kiểm tra trên Windows

UE 5.9 đã nạp đủ 24 mục thay thế. Cả bốn bài kiểm thử OceanSurvival đều đạt. Thư mục Content tăng khoảng 236 MiB với 65 tệp uasset. Đã bật hỗ trợ Instanced Static Mesh cho vật liệu granite và giảm độ sáng cỏ sau khi chụp thử.

| Điểm đo | Model gốc | Cập nhật Fab |
|---|---:|---:|
| Rừng tre | 59,7 FPS | 54,6 FPS |
| Bờ suối | 56,3 FPS | 52,3 FPS |

Đo bằng OceanStills trong chế độ game trên i3-12100F và GTX 1660 SUPER, DirectX 12, SM5, đầu ra 1280 × 720 với r.ScreenPercentage 75. Mỗi số là 1.000 chia cho thời gian khung hình trung bình (ms) của 40 khung hình sau khi khởi động tại cùng góc máy. Hai lượt đo ngắn chỉ đại diện cho hai cảnh này. Chưa kiểm thử bản đóng gói.

## Các gói đang dùng

| Gói | Tác giả | Vị trí |
|---|---|---|
| [Megaplants: Giant Bamboo](https://www.fab.com/listings/73f94dc9-9642-4c44-9f8e-c37eebe3205c) | Quixel Megaplants | Tre trưởng thành và tre non |
| [Megaplants: Bracken Fern](https://www.fab.com/listings/4d60e635-7a49-4f19-818c-d018046be39f) | Quixel Megaplants | Dương xỉ rừng và ven khe |
| [Megaplants: Common Bulrush](https://www.fab.com/listings/764be2a2-72e0-4fb8-8108-532a4a3dc046) | Quixel Megaplants | Cây mọc dọc suối |
| [interactive Open World Foliage](https://www.fab.com/listings/eba98f8c-d99a-4f60-8495-5db0e62666ff) | Project Nature | Bảy mẫu cỏ và một mẫu hoa |
| [Rock Environment Pack](https://www.fab.com/listings/06a642fd-6639-4831-9230-18c91cae5ec2) | PixelForgeESP | Vách núi, đá ven bờ, đá tảng và các khối đá trong khe |
| [Rock Granite](https://www.fab.com/listings/481b2d60-e602-40b7-82b6-51eeb938ad34) | Quixel Megascans | Đá granite trong suối, bản Medium 2K |

## Cách tích hợp

Game dùng 21 mesh cho 24 loại cảnh vật. [FabGrove.h](../Source/OceanSurvival/Visuals/FabGrove.h) chứa đường dẫn và kích thước theo cm. [OceanWorld.cpp](../Source/OceanSurvival/World/OceanWorld.cpp) giữ vật liệu gốc của từng mesh Fab, đặt chúng theo vị trí, góc và tỉ lệ của bộ sinh đảo. Cụm tre có ba thân dùng chung điểm va chạm. Cây dừa chặt được, vật phẩm, mặt đất, đường đi và hải đồ giữ nguyên.

Ba cây Quixel đã được xuất thành static mesh và giảm lưới trong UE5. Chúng dùng vật liệu từ Procedural Vegetation Editor và không chạy mô phỏng Dynamic Wind của skeletal mesh. Không cần tải lại đồ thị tạo cây. Giữ plugin Procedural Vegetation Editor bật để UE tìm thấy các vật liệu cha.

| Mesh | Số tam giác từ gần đến xa |
|---|---|
| SM_OSV_GiantBamboo | 34.752 → 15.291 → 7.298 → 3.649 |
| SM_OSV_Bracken | 9.289 → 3.437 → 1.115 → 419 |
| SM_OSV_Bulrush | 1.698 → 646 → 179 |

Để đối chiếu cảnh cũ, thêm `-OceanOriginalGrove` khi chạy game. Nếu thiếu mesh Fab, game tự dùng lại mesh cũ ở vị trí tương ứng. Xem dòng `OceanFab` trong nhật ký UE5. Bài kiểm thử `OceanSurvival.Content.FabGrove` kiểm tra tên, mesh, vật liệu và tọa độ sau khi xoay và đổi tỉ lệ.

## Các mục còn lại trong lần rà soát 30 mục

- Bản đồ 4 × 4 km và vật liệu Landscape dùng cách dựng địa hình khác với lưới đảo do game tạo. [FREE 4x4km Coastal Landscape Sample](https://www.fab.com/listings/fe1373c0-969d-4ebf-a8f0-9468fd29d239), [Landscape Material \| MW Landscape Auto Material](https://www.fab.com/listings/6602874e-ef24-48c9-9055-a7ac07384696).
- Fab đánh dấu hai mục này chỉ tham chiếu trong UEFN. [Granite Rock](https://www.fab.com/listings/f749d09f-9309-43cb-ae0d-41c39cab58d7), [Granite Rock](https://www.fab.com/listings/d1777536-668e-47c7-8506-e600d0900eed).
- Giữ thông biển và rừng nhiệt đới hiện tại. Các loài ôn đới, cây vùng khô và cây bụi dưới đây ít phù hợp hơn. Đã thử tạo cây thông Aleppo ở dự án kiểm tra. [European Beech](https://www.fab.com/listings/d11cc01d-9422-41b7-950f-416c9ce79caf), [temperate Vegetation: Spruce Forest](https://www.fab.com/listings/f8044501-17a2-498f-b198-5f1bc71ee87a), [Megaplants: European Aspen](https://www.fab.com/listings/ffa90e1a-e420-43d6-ade3-daa4bc189a0a), [Megaplants: European Spindle](https://www.fab.com/listings/f32d5cdc-de95-4ec1-a0b1-fc501ea5e0c5), [Megaplants: Japanese Knotweed](https://www.fab.com/listings/0e591865-17f2-419d-8cd6-589809eed5df), [Megaplants: Common Heather](https://www.fab.com/listings/5d88b60a-524c-4774-a9d7-7e1cd4510be6), [Megaplants: Ginkgo](https://www.fab.com/listings/53f033c3-00ec-425b-b44e-65c04fdbd2b0), [Megaplants: Beach Rose](https://www.fab.com/listings/d70e1181-f58e-4e8d-b22a-e6c1864770e8), [Megaplants: Norway Maple Forest](https://www.fab.com/listings/e789ad04-cf79-4973-adb0-85c794d77144), [Megaplants: Aleppo Pine](https://www.fab.com/listings/a441387b-c3e0-4982-82c4-5f661ccca6dd), [Megaplants: Goat Willow](https://www.fab.com/listings/7186b73d-7bca-4095-b195-15f050262c64), [Megaplants: Utah Juniper](https://www.fab.com/listings/a61404da-1613-47ec-b76f-ad1a9bf0e202), [Megaplants: Silver Birch](https://www.fab.com/listings/94262633-61ed-4f4b-993e-dbc24af3e6ba), [Megaplants: Common Hazel](https://www.fab.com/listings/27ded0d2-8bb2-4e44-a795-3a35725af218), [Megaplants: Black Alder](https://www.fab.com/listings/9257b627-e37a-4112-82c7-4a99c1a8aec6), [Megaplants: Greasewood](https://www.fab.com/listings/1b8d0a76-276f-406e-9536-330243bb42cf), [Megaplants: European Hornbeam](https://www.fab.com/listings/43679e75-6ed0-4b03-9288-9e2bc49376d2), [Megaplants: Arroyo Willow](https://www.fab.com/listings/e4d8b9dc-5ca8-4b44-8a89-a4ebbcaf163e).
- Đã có đá và cây được chọn riêng cho đảo nên bỏ qua các bộ cảnh tổng hợp và hang động. [Open World Demo Collection](https://www.fab.com/listings/3262ab8f-f64a-4124-8efd-82cb19df6249), [Soul: Cave](https://www.fab.com/listings/75f42402-40bb-4a1b-b557-18e2c9604273).
